/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Connection.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/03/17 11:34:04 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/29 10:01:16 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Connection.hpp"

#include <sys/epoll.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGI.hpp"
#include "cgi/CGIProcess.hpp"
#include "cgi/CGIResponse.hpp"
#include "config/RouteView.hpp"
#include "config/ServerRegistry.hpp"
#include "http/HTTPCookie.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPStatus.hpp"
#include "http/HTTPUtils.hpp"
#include "http/HTTPValidator.hpp"
#include "http/ResponseFactory.hpp"
#include "http/SessionManager.hpp"
#include "router/Router.hpp"
#include "string.hpp"

namespace fs = std::filesystem;

namespace
{

  fs::path MakeUploadTempPath(int client_fd)
  {
    static std::uint64_t counter = 0;
    fs::path dir = "./www/.upload_tmp";
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir / ("up_" + std::to_string(client_fd) + "_" + std::to_string(++counter) + ".tmp");
  }

}  // namespace

Connection::State Connection::FailRequest(ValidationResult error)
{
  QueueError(error);
  closeAfterSend_ = true;
  matchedRoute_ = nullptr;
  matchedHost_.clear();
  return State::kKeepAlive;
}

Connection::ConnectionResult Connection::ProcessInput(std::string_view in, const Router& router,
                                                      const ServerRegistry& serverRegistry,
                                                      SessionManager& sessionManager)
{
  std::vector<cgi::CGIProcess> cgiProcesses;

  while (true)
  {
    // Parse And Validate request
    {
      HTTPParser::ParseResult result = parser_.Parse(in);
      in = {};

      if (result == HTTPParser::ParseResult::kNeedMoreData)
        return {State::kKeepAlive, std::move(cgiProcesses)};

      if (result == HTTPParser::ParseResult::kError)
        return {FailRequest(parser_.GetError()), std::move(cgiProcesses)};

      if (result == HTTPParser::ParseResult::kHeadersDone)
      {
        std::optional<ValidationResult> headerError = HandleHeadersDone(serverRegistry);
        if (headerError)
        {
          parser_.ResetNextRequest();
          return {FailRequest(*headerError), std::move(cgiProcesses)};
        }
        continue;
      }
    }

    HTTPRequest request = parser_.TakeRequest();
    const RouteView* route = matchedRoute_;
    parser_.ResetNextRequest();
    matchedRoute_ = nullptr;

    std::variant<std::monostate, HTTPResponse, cgi::CGIProcess> dispatchResponse;
    if (route == nullptr)
    {
      dispatchResponse = HTTP::response::MakeError(HTTP::Status::kNotFound);
    }
    else
    {
      dispatchResponse = router.Dispatch(request, *route, serverRegistry, ipport_, socket_.GetSocketInfo());
    }

    if (std::holds_alternative<HTTPResponse>(dispatchResponse))
    {
      HTTPResponse& httpResponse = std::get<HTTPResponse>(dispatchResponse);
      sessionManager.UseOrCreateSession(request, httpResponse);
      const bool closeAfter = CheckConnectionClose(request, httpResponse);
      if (closeAfter)
        httpResponse.SetHeader("Connection", "close");
      QueueResponse(httpResponse, closeAfter);
      if (closeAfter)
        return {State::kKeepAlive, std::move(cgiProcesses)};
    }
    else
    {
      cgi::CGIProcess& cgiProcess = std::get<cgi::CGIProcess>(dispatchResponse);
      const bool isComplete = cgiProcess.GetRequest().IsClosedConnection();
      QueueCgiResponse(cgiProcess.GetSocket().GetFD(), isComplete);
      cgiProcesses.emplace_back(std::move(cgiProcess));
      if (isComplete)
      {
        return {State::kKeepAlive, std::move(cgiProcesses)};
      }
    }
  }
}

Connection::Connection(Socket socket)
    : socket_(std::move(socket)), matchedRoute_(nullptr), remaining_(0), closeAfterSend_(false), peerClosed_(false)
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

bool Connection::HasPauseReading(void) const
{
  return closeAfterSend_ || outputQueue_.size() > 64;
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
  matchedRoute_ = nullptr;
  matchedHost_.clear();
  ipport_ = {};

  socket_.Reset();
  parser_.Reset();
}

/********************************************* Event Handlers *********************************************************/

Connection::ConnectionResult Connection::HandleRequest(const IpPort& ipport, const Router& router,
                                                       const ServerRegistry& serverRegistry,
                                                       SessionManager& sessionManager)
{
  ipport_ = ipport;
  std::vector<cgi::CGIProcess> cgiProcesses;

  std::string msg;
  const ReadResult result = ReadOnce(msg);
  if (result == ReadResult::kClosed)
  {
    peerClosed_ = true;
    return {outputQueue_.empty() ? State::kClose : State::kKeepAlive, std::move(cgiProcesses)};
  }
  if (result == ReadResult::kFatal)
    return {State::kError, std::move(cgiProcesses)};
  return ProcessInput(msg, router, serverRegistry, sessionManager);
}

Connection::State Connection::HandleResponse(void)
{
  if (outputQueue_.empty())
  {
    return (closeAfterSend_ || peerClosed_) ? State::kClose : State::kKeepAlive;
  }

  PendingResponse& output = outputQueue_.front();
  if (output.state_ == PendingResponse::State::kWaiting)
  {
    return State::kKeepAlive;
  }
  const ssize_t ret = socket_.Send(output.wire_, output.remaining_);
  if (ret < 0)
  {
    return State::kError;
  }
  if (ret == 0)
  {
    return State::kKeepAlive;
  }

  // If fully sent current front item, pop and continue finishing.
  if (output.remaining_ == 0)
  {
    outputQueue_.pop_front();
    return (outputQueue_.empty() && (closeAfterSend_ || peerClosed_)) ? State::kClose : State::kKeepAlive;
  }
  return State::kKeepAlive;
}

/********************************************* Queue Response *********************************************************/

void Connection::QueueResponse(const HTTPResponse& response, bool closeAfter)
{
  std::string wire{HTTP::wire::SerializeResponse(response)};
  if (!isFirstResponse_)
    wire.insert(0, "\r\n");

  closeAfterSend_ = closeAfterSend_ || closeAfter;
  outputQueue_.emplace_back(PendingResponse::State::kReady, -1, std::move(wire), closeAfterSend_);
  isFirstResponse_ = false;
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

void Connection::QueueCgiResponse(const int cgiFd, bool closeAfter)
{
  closeAfterSend_ = closeAfterSend_ || closeAfter;
  outputQueue_.emplace_back(PendingResponse::State::kWaiting, cgiFd, "", closeAfterSend_);
  isFirstResponse_ = false;
}

void Connection::UpdateCgiErrorResponse(const int cgiFd, const cgi::CGIRequest& cgiRequest, const Router& router,
                                        const ServerRegistry& serverRegistry)
{
  HTTPResponse httpResponse;
  if (cgiRequest.GetRouteView().errorPages.count(static_cast<int>(HTTP::Status::kInternalServerError)) > 0)
  {
    httpResponse = router.ApplyErrorPage(HTTP::Status::kInternalServerError, cgiRequest.GetRouteView(), serverRegistry,
                                         cgiRequest.GetIpPortServer(), cgiRequest.GetHostname());
  }
  else
  {
    httpResponse = HTTP::response::MakeError(HTTP::Status::kInternalServerError);
  }

  auto it = std::find_if(outputQueue_.begin(), outputQueue_.end(),
                         [cgiFd](const PendingResponse& output)
                         {
                           return output.cgiFd_ == cgiFd;
                         });
  assert(it != outputQueue_.end());

  std::string wire;
  if (!isFirstResponse_)
  {
    wire.append("\r\n");
  }
  wire.append(HTTP::wire::SerializeResponse(httpResponse));
  it->remaining_ = wire.length();
  it->wire_ = std::move(wire);
  it->state_ = PendingResponse::State::kReady;
}

void Connection::UpdateCgiResponse(const int cgiFd, const cgi::CGIResponse& response)
{
  auto it = std::find_if(outputQueue_.begin(), outputQueue_.end(),
                         [cgiFd](const PendingResponse& output)
                         {
                           return output.cgiFd_ == cgiFd;
                         });
  assert(it != outputQueue_.end());

  std::string wire;
  if (!isFirstResponse_)
  {
    wire.append("\r\n");
  }
  wire.append(response.SerializeAsHttp());
  it->remaining_ = wire.length();
  it->wire_ = std::move(wire);
  it->state_ = PendingResponse::State::kReady;
}

std::optional<cgi::CGIProcess> Connection::RedirectCgiResponse(const int cgiFd, const std::string& localTarget,
                                                               const IpPort& ipPortServer, const std::string& hostname,
                                                               const Router& router,
                                                               const ServerRegistry& serverRegistry)
{
  auto it = std::find_if(outputQueue_.begin(), outputQueue_.end(),
                         [cgiFd](const PendingResponse& output)
                         {
                           return output.cgiFd_ == cgiFd;
                         });
  assert(it != outputQueue_.end());

  HTTPRequest httpRequest;
  httpRequest.SetMethod(HTTP::Method::kGet);
  httpRequest.SetTarget(localTarget);

  std::variant<std::monostate, HTTPResponse, cgi::CGIProcess> dispatchResponse;
  const RouteView* route = serverRegistry.GetRouteView(ipPortServer.ip, ipPortServer.port, hostname, localTarget);
  if (route == nullptr)
  {
    dispatchResponse = HTTP::response::MakeError(HTTP::Status::kNotFound);
  }
  else
  {
    dispatchResponse = router.Dispatch(httpRequest, *route, serverRegistry, ipport_, socket_.GetSocketInfo());
  }

  if (std::holds_alternative<HTTPResponse>(dispatchResponse))
  {
    HTTPResponse& httpResponse = std::get<HTTPResponse>(dispatchResponse);
    if (it->closeAfter_)
      httpResponse.SetHeader("Connection", "close");
    // sessionManager.UseOrCreateSession(httpRequest, httpResponse); // TODO: session??

    std::string wire;
    if (!isFirstResponse_)
    {
      wire.append("\r\n");
    }
    wire.append({HTTP::wire::SerializeResponse(httpResponse)});
    it->wire_ = wire;
    it->remaining_ = it->wire_.length();
    it->state_ = PendingResponse::State::kReady;
    return std::nullopt;
  }

  // TODO: should there be a limit for cgi redirections or spawned processes
  cgi::CGIProcess& cgiProcess = std::get<cgi::CGIProcess>(dispatchResponse);
  it->cgiFd_ = cgiProcess.GetSocket().GetFD();
  return std::move(cgiProcess);
}

/*************************************** Parsing / Validation / Body **************************************************/

// After ValidateRequest(request) == kOk:
// - transfer-encoding is either absent or exactly "chunked"
// - transfer-encoding and content-length are not both present
// - content-length (if present) is valid and within limits
void Connection::InitBodyParser(HTTPParser& parser, const HTTPRequest& request)
{
  if (request.IsChunked())
    return parser.SetChunked();

  std::optional<std::size_t> len = request.GetContentLength();
  if (len)
    return parser.SetContentLength(*len);

  parser.SetNoBody();
}

std::optional<ValidationResult> Connection::ValidatePartialRequest(HTTPRequest& request)
{
  const ValidationResult validationResult = ValidateRequest(request);
  if (validationResult == ValidationResult::kOk)
    return std::nullopt;

  Logger::Log(LogLevel::ERROR, "Connection: Validation error ({}) on request [{} {}] from client {}",
              static_cast<int>(validationResult), request.GetMethodString(), request.GetTarget(), socket_.GetFD());

  return validationResult;
}

void Connection::MatchRouteAndApplyLimits(const ServerRegistry& serverRegistry, const HTTPRequest& request)
{
  std::string_view hostname{request.GetHost()};
  std::string_view targetPath{request.GetPath()};

  Logger::Log(LogLevel::INFO, "lookup ip='{}' port='{}' host='{}' path='{}'", ipport_.ip, ipport_.port, hostname,
              targetPath);

  matchedRoute_ = serverRegistry.GetRouteView(ipport_.ip, ipport_.port, hostname, targetPath);
  if (matchedRoute_ != nullptr)
    parser_.SetMaxBody(matchedRoute_->clientMaxBody);
  else
    parser_.SetMaxBody(HTTP::kMaxBodySize);
}

std::optional<ValidationResult> Connection::ConfigureBodyStorage(HTTPRequest& request)
{
  const bool isChunked = request.IsChunked();
  const std::optional<std::size_t> contentLength = request.GetContentLength();

  if (isChunked || (contentLength && *contentLength >= HTTP::kMemoryThreshold))
  {
    const fs::path tempPath = MakeUploadTempPath(socket_.GetFD());
    request.SetBodyFilePath(tempPath);

    std::unique_ptr<FileSink> sink = std::make_unique<FileSink>(tempPath);
    if (!sink->IsOpen())
      return ValidationResult::kInternalServerError;

    parser_.SetBodySink(std::move(sink));
  }
  else
  {
    parser_.SetBodySink(std::make_unique<MemorySink>(request));
  }

  return std::nullopt;
}

std::optional<ValidationResult> Connection::AttachRequestCookies(HTTPRequest& request)
{
  if (HTTP::cookie::AttachCookies(request))
    return std::nullopt;

  return ValidationResult::kBadRequest;
}

std::optional<ValidationResult> Connection::HandleHeadersDone(const ServerRegistry& serverRegistry)
{
  HTTPRequest& request = parser_.GetRequestMutable();

  if (std::optional<ValidationResult> validationError = ValidatePartialRequest(request))
    return validationError;

  MatchRouteAndApplyLimits(serverRegistry, request);

  if (std::optional<ValidationResult> storageError = ConfigureBodyStorage(request))
    return storageError;

  if (std::optional<ValidationResult> cookieError = AttachRequestCookies(request))
    return cookieError;

  InitBodyParser(parser_, request);
  return std::nullopt;
}

bool Connection::CheckConnectionClose(const HTTPRequest& request, const HTTPResponse& response) const
{
  return String::IsCloseToken(request.GetFirstHeaderValueOf("connection")) ||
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
