/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Connection.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/17 11:34:04 by jboon             #+#    #+#             */
/*   Updated: 2026/04/01 10:29:55 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Connection.hpp"

#include <sys/epoll.h>

#include <filesystem>
#include <string>
#include <string_view>

#include "Logger.hpp"
#include "http/HTTPCookie.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPUtils.hpp"
#include "http/SessionManager.hpp"
#include "router/Router.hpp"
#include "string.hpp"
#include "http/ResponseFactory.hpp"
#include "config/RouteView.hpp"

namespace
{
  namespace fs = std::filesystem;

  fs::path MakeUploadTempPath(int client_fd)
  {
    static std::uint64_t counter = 0;
    fs::path dir = "./www/.upload_tmp";
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir / ("up_" + std::to_string(client_fd) + "_" + std::to_string(++counter) + ".tmp");
  }

  std::string NormalizeHost(std::string_view host)
  {
    std::string s(host);

    if (s.empty())
      return s;

    // simple IPv4 / hostname case: host:port
    const std::size_t colon = s.rfind(':');
    if (colon != std::string::npos)
    {
      // ignore IPv6 for now if you want, or handle bracketed form separately
      if (s.find(']') == std::string::npos && s.find(':') == colon)
        s.erase(colon);
    }
    return s;
  }
}  // namespace

Connection::State Connection::ProcessInput(std::string_view in, SessionManager& session_manager)
{
  while (true)
  {
    HTTPParser::ParseResult result = parser_.Parse(in);
    in = {};

    if (result == HTTPParser::ParseResult::kNeedMoreData)
      return State::kKeepAlive;

    if (result == HTTPParser::ParseResult::kError)
    {
      Logger::Log(LogLevel::ERROR, "Connection: Bad request from client {} - Parser error", socket_);
      QueueError(parser_.GetError());
      closeAfterSend_ = true;
      return State::kKeepAlive;
    }

    if (result == HTTPParser::ParseResult::kHeadersDone)
    {
      if (!HandleHeadersDone())
        return State::kKeepAlive;
      continue;
    }

    HTTPRequest req = parser_.TakeRequest();
    parser_.ResetNextRequest();

    std::string hostName(NormalizeHost(req.GetFirstHeaderValueOf("host")));
    std::string targetPath(req.GetPath());

    const RouteView* route = serverRegistry_->GetRouteView(ipport_.ip, ipport_.port, hostName, targetPath);

    HTTPResponse resp;

    if (route == NULL)
    {
      resp = HTTP::response::MakeError(HTTP::Status::kNotFound);
    }
    else
    {
      resp = DispatchRequest(req, *route);
    }
    session_manager.UseOrCreateSession(req, resp);

    const bool closeAfter = CheckConnectionClose(&req, resp);
    if (closeAfter)
      resp.SetHeader("Connection", "close");

    QueueResponse(resp, closeAfter);

    if (closeAfter)
      return State::kKeepAlive;
  }
}

Connection::Connection(Socket socket)
    : socket_(std::move(socket)), remaining_(0), closeAfterSend_(false), peerClosed_(false)
{
}

void Connection::SetPeerClosed(bool close)
{
  peerClosed_ = close;
}

bool Connection::HasPendingOutput(void) const
{
  return !outputQueue_.empty();
}

bool Connection::WantsWrite(void) const
{
  return !outputQueue_.empty();
}

const Socket& Connection::GetSocket(void) const
{
  return socket_;
}

void Connection::Clear(void)
{
  outputQueue_.clear();
  remaining_ = 0;
  closeAfterSend_ = false;
  peerClosed_ = false;

  socket_.Reset();
  parser_.Reset();
}

/********************************************* Event Handlers *********************************************************/

HTTPResponse Connection::DispatchRequest(const HTTPRequest& req, const RouteView& route)
{
  return router_->Dispatch(req, route);
}

Connection::State Connection::HandleRequest(const IpPort& ipport, const Router& router,
                                            const ServerRegistry& serverRegistry, SessionManager& session_manager)
{
  // TODO: Make use of these members
  ipport_ = ipport;
  serverRegistry_ = &serverRegistry;
  router_ = &router;

  std::string msg;
  const ReadResult rr = ReadOnce(msg);

  if (rr == ReadResult::kClosed)
  {
    peerClosed_ = true;
    return outputQueue_.empty() ? State::kClose : State::kKeepAlive;
  }
  if (rr == ReadResult::kFatal)
    return State::kError;
  if (rr == ReadResult::kEmpty)
    return State::kKeepAlive;

  return ProcessInput(msg, session_manager);
}

Connection::State Connection::HandleResponse(void)
{
  if (outputQueue_.empty())
  {
    return (closeAfterSend_ || peerClosed_) ? State::kClose : State::kKeepAlive;
  }

  const std::string& out = outputQueue_.front();
  if (remaining_ == 0)
    remaining_ = out.length();

  const ssize_t ret = socket_.Send(out, remaining_);
  if (ret < 0)
  {
    return State::kError;
  }
  if (ret == 0)
  {
    return State::kKeepAlive;
  }

  // If fully sent current front item, pop and continue finishing.
  if (remaining_ == 0)
  {
    outputQueue_.pop_front();
    return (outputQueue_.empty() && (closeAfterSend_ || peerClosed_)) ? State::kClose : State::kKeepAlive;
  }
  return State::kKeepAlive;
}

/********************************************* Queue Response *********************************************************/

void Connection::QueueResponse(const HTTPResponse& resp, bool closeAfter)
{
  std::string wire = HTTP::wire::SerializeResponse(resp);

  if (!outputQueue_.empty())
    wire.insert(0, "\r\n");

  outputQueue_.push_back(std::move(wire));
  closeAfterSend_ = closeAfterSend_ || closeAfter;

  if (outputQueue_.size() == 1)
    remaining_ = 0;
}

void Connection::QueueError(ValidationResult result)
{
  HTTPResponse response;
  response.SetStatus(HTTP::ToHTTPStatus(result));
  response.SetHeader("Content-Type", "text/plain");
  response.SetBody(response.GetReason() + "\n");
  response.SetHeader("Connection", "close");
  QueueResponse(response, true);
}

/*************************************** Parsing / Validation / Body **************************************************/

// After ValidateRequest(req) == kOk:
// - transfer-encoding is either absent or exactly "chunked"
// - transfer-encoding and content-length are not both present
// - content-length (if present) is valid and within limits
void Connection::InitBodyParser(HTTPParser& parser, const HTTPRequest& req)
{
  if (req.IsChunked())
    return parser.SetChunked();

  if (auto len = req.GetContentLength())
    return parser.SetContentLength(*len);

  parser.SetNoBody();
}

bool Connection::HandleHeadersDone(void)
{
  HTTPRequest& partial = parser_.GetRequestMutable();
  const ValidationResult vr = ValidateRequest(partial);

  if (vr != ValidationResult::kOk)
  {
    Logger::Log(LogLevel::ERROR, "Connection: Validation error ({}) on req [{} {}] from client {}",
                static_cast<int>(vr), partial.GetMethodString(), partial.GetTarget(), socket_.GetFD());
    QueueError(vr);
    closeAfterSend_ = true;
    parser_.ResetNextRequest();
    return false;
  }

  std::string hostName(NormalizeHost(partial.GetFirstHeaderValueOf("host")));
  std::string targetPath(partial.GetPath());

  const RouteView* route = serverRegistry_->GetRouteView(ipport_.ip, ipport_.port, hostName, targetPath);

  if (route != NULL)
    parser_.SetMaxBody(route->clientMaxBody);
  else
    parser_.SetMaxBody(HTTP::kMaxBodySize);

  HTTPRequest& reqMut = parser_.GetRequestMutable();
  const bool isChunked = partial.IsChunked();
  const std::optional<std::size_t> lenOpt = partial.GetContentLength();

  if (isChunked || (lenOpt && *lenOpt >= HTTP::kMemoryThreshold))
  {
    const fs::path tmp = MakeUploadTempPath(socket_.GetFD());
    reqMut.SetBodyFilePath(tmp);
    parser_.SetBodySink(std::make_unique<FileSink>(tmp));
  }
  else
  {
    parser_.SetBodySink(std::make_unique<MemorySink>(reqMut));
  }

  if (!HTTP::cookie::AttachCookies(partial))
  {
    QueueError(ValidationResult::kBadRequest);
    closeAfterSend_ = true;
    parser_.ResetNextRequest();
    return false;
  }

  InitBodyParser(parser_, partial);
  return true;
}

bool Connection::CheckConnectionClose(const HTTPRequest* request, const HTTPResponse& response) const
{
  return String::IsCloseToken(request->GetFirstHeaderValueOf("connection")) ||
         String::IsCloseToken(response.GetFirstHeaderValueOf("connection"));
}

/*********************************************** SOCKET I/O ***********************************************************/

Connection::ReadResult Connection::ReadOnce(std::string& out)
{
  out.clear();
  const ssize_t bytes = socket_.Recv(out);

  if (bytes == 0)
    return ReadResult::kClosed;
  if (bytes < 0)
    return ReadResult::kFatal;
  return ReadResult::kOk;
}
