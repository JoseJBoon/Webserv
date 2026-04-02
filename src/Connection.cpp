/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Connection.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/03/17 11:34:04 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/02 12:34:59 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Connection.hpp"

#include <sys/epoll.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

#include "Logger.hpp"
#include "config/RouteView.hpp"
#include "config/ServerRegistry.hpp"
#include "http/HTTPCookie.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPUtils.hpp"
#include "http/ResponseFactory.hpp"
#include "http/HTTPValidator.hpp"
#include "http/SessionManager.hpp"
#include "router/Router.hpp"
#include "string.hpp"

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
}  // namespace

Connection::State Connection::ProcessInput(std::string_view in, const Router& router,
                                           const ServerRegistry& serverRegistry, SessionManager& sessionManager)
{
  while (true)
  {
    HTTPParser::ParseResult result = parser_.Parse(in);
    in = {};

    if (result == HTTPParser::ParseResult::kNeedMoreData)
      return State::kKeepAlive;

    if (result == HTTPParser::ParseResult::kError)
    {
      QueueError(parser_.GetError());
      closeAfterSend_ = true;
      matchedRoute_ = NULL;
      return State::kKeepAlive;
    }

    if (result == HTTPParser::ParseResult::kHeadersDone)
    {
      if (!HandleHeadersDone(serverRegistry))
      {
        matchedRoute_ = NULL;
        return State::kKeepAlive;
      }
      continue;
    }

    HTTPRequest req = parser_.TakeRequest();
    parser_.ResetNextRequest();

    const RouteView* route = matchedRoute_;
    matchedRoute_ = NULL;

    HTTPResponse resp;
    if (route == NULL)
      resp = HTTP::response::MakeError(HTTP::Status::kNotFound);
    else
      resp = DispatchRequest(req, *route, router);

    sessionManager.UseOrCreateSession(req, resp);

    const bool closeAfter = CheckConnectionClose(&req, resp);
    if (closeAfter)
      resp.SetHeader("Connection", "close");

    QueueResponse(resp, closeAfter);

    if (closeAfter)
      return State::kKeepAlive;
  }
}

Connection::Connection(Socket socket)
    : socket_(std::move(socket)), matchedRoute_(NULL), remaining_(0), closeAfterSend_(false), peerClosed_(false)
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

const Socket& Connection::GetSocket(void) const
{
  return socket_;
}

const RouteView* Connection::GetMatchedRoute() const
{
  return matchedRoute_;
}

void Connection::Clear(void)
{
  outputQueue_.clear();
  remaining_ = 0;
  closeAfterSend_ = false;
  peerClosed_ = false;
  matchedRoute_ = NULL;

  socket_.Reset();
  parser_.Reset();
}

/********************************************* Event Handlers *********************************************************/

HTTPResponse Connection::DispatchRequest(const HTTPRequest& req, const RouteView& route, const Router& router)
{
  return router.Dispatch(req, route);
}
Connection::State Connection::HandleRequest(const IpPort& ipport, const Router& router,
                                            const ServerRegistry& serverRegistry, SessionManager& sessionManager)
{
  ipport_ = ipport;

  std::string msg;
  const ReadResult rr = ReadOnce(msg);
  if (rr == ReadResult::kClosed)
  {
    peerClosed_ = true;
    return outputQueue_.empty() ? State::kClose : State::kKeepAlive;
  }
  if (rr == ReadResult::kFatal)
    return State::kError;
  return ProcessInput(msg, router, serverRegistry, sessionManager);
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

bool Connection::HandleHeadersDone(const ServerRegistry& serverRegistry)
{
  matchedRoute_ = NULL;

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

  std::string hostName(partial.GetFirstHeaderValueOf("host"));
  Logger::Log(LogLevel::INFO, "Connection Partial: Host name: {}", hostName);

  std::string targetPath(partial.GetPath());

  Logger::Log(LogLevel::INFO, "lookup ip='{}' port='{}' host='{}' path='{}'", ipport_.ip, ipport_.port, hostName,
              targetPath);
  matchedRoute_ = serverRegistry.GetRouteView(ipport_.ip, ipport_.port, hostName, targetPath);

  if (matchedRoute_ != NULL)
    parser_.SetMaxBody(matchedRoute_->clientMaxBody);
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
    matchedRoute_ = NULL;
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
