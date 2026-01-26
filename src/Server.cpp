/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/13 19:08:02 by bewong            #+#    #+#             */
/*   Updated: 2026/01/24 17:30:51 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Server.hpp"

#include <sys/epoll.h>

#include <cassert>
#include <cstring>
#include <string>

#include "Logger.hpp"
#include "exception/ServerException.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPStatus.hpp"
#include "http/HTTPUtils.hpp"
#include "http/HTTPValidator.hpp"
#include "io/Socket.hpp"
#include "string.hpp"

Server::Server(const char* service) : socket_(Socket::CreateSocket(nullptr, service, AI_PASSIVE))
{
  socket_.SetNonBlocking(true);
  const int yes{1};
  socket_.SetSockOpt(SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
  // By default dual stack socket is enabled on linux systems, but on other systems you might need to enable it
  const int no{0};
  socket_.SetSockOpt(IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
  socket_.Bind();

  Logger::Log(LogLevel::INFO, "Server succesfully created and is bound to the socket <{}>", socket_);
}

Server::~Server(void)
{
  Logger::Log(LogLevel::INFO, "Server <{}> shutting down with {} active connections", socket_, connections_.size());
}

void Server::ListenAndRegister(EpollManager& manager2, int max_connections)
{
  socket_.Listen(max_connections);
  manager2.AddFd(static_cast<int>(socket_), EPOLLIN | EPOLLERR,
                 [this](EpollManager& manager, const struct epoll_event& event)
                 {
                   this->Accept(manager, event);
                 });
  Logger::Log(LogLevel::INFO, "Server is now listening on socket <{}>", socket_);
}

void Server::Accept(EpollManager& manager, const struct epoll_event& event)
{
  // TODO: What should happen to the server? finish up the pending request or force close all the connections?
  if ((event.events & EPOLLERR) == EPOLLERR)
  {
    manager.RemoveFd(socket_.GetFD());
    throw ServerException("Server", "broken socket");
  }

  const int max_accept = 100;
  auto callback = [this](EpollManager& manager, const struct epoll_event& event)
  {
    this->HandleRequest(manager, event);
  };

  for (int i = 0; i < max_accept; ++i)
  {
    Socket client{socket_.Accept4(SOCK_NONBLOCK)};
    if (client.GetFD() == -1)
      break;

    auto [it, status] = connections_.emplace(client.GetFD(), Connection{client});
    if (!status)
    {
      Logger::Log(LogLevel::CRITICAL,
                  "Server <{}> tried to emplace for <{}> but an entry was already there and will now reset the "
                  "Connection state",
                  socket_, client);
      it->second.Clear();
      it->second.socket = std::move(client);
    }

    try
    {
      manager.AddFd(client.GetFD(), EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP, callback);
      Logger::Log(LogLevel::INFO, "Server <{}> accepted client connection <{}>", socket_, client);
    }
    catch (const std::exception& ex)
    {
      Logger::Log(LogLevel::ERROR,
                  "Server <{}> unable to register the client <{}> into the poll: {}. Dropping the connection!", socket_,
                  client, ex.what());
      // TODO: Send HTTP 5xx response directly before closing the connection
      CloseConnection(manager, it);
    }
  }
}

void Server::CloseConnection(EpollManager& manager, ConnectionIterator it)
{
  Logger::Log(LogLevel::INFO, "Server <{}> closing <{}> connection", socket_, it->first);
  manager.RemoveFd(it->first);
  connections_.erase(it);
}

Server::ReadResult Server::ReadOnce(Connection& c, std::string& out, int client_fd)
{
  out.clear();
  const ssize_t bytes = c.socket.Recv(out);

  if (bytes == 0)
  {
    Logger::Log(LogLevel::INFO, "Server <{}> connection with <{}> got closed by client", socket_, client_fd);
    return ReadResult::Closed;
  }
  if (bytes < 0)
  {
    Logger::Log(LogLevel::ERROR, "Recv failed ({})! Server <{}> closing connection <{}>", errno, socket_, client_fd);
    return ReadResult::Fatal;
  }
  return ReadResult::Ok;
}

// After ValidateRequest(req) == OK:
// - transfer-encoding is either absent or exactly "chunked"
// - transfer-encoding and content-length are not both present
// - content-length (if present) is valid and within limits
void Server::InitBodyParser(HTTPParser& parser, const HTTPRequest& req)
{
  if (req.HasHeader("transfer-encoding"))
    return parser.SetChunked();

  if (auto len = req.GetContentLength())
    return parser.SetContentLength(*len);

  parser.SetNoBody();
}

bool Server::HandleHeadersDone(EpollManager& manager, ConnectionIterator it, Connection& connection, int client_fd)
{
  const HTTPRequest& partial = connection.parser.GetRequest();
  const ValidationResult vr = ValidateRequest(partial);

  if (vr != ValidationResult::OK)
  {
    Logger::Log(LogLevel::ERROR, "Validation error ({}) on req [{} {}] from client {}", (int)vr,
                partial.GetMethodString(), partial.GetTarget(), client_fd);

    QueueError(manager, it, vr);
    connection.closeAfterSend = true;
    connection.parser.ResetNextRequest();  // avoid re-validating same request
    return true;                           // keep draining pipelined buffered reqs (your policy)
  }

  InitBodyParser(connection.parser, partial);
  return true;
}

bool Server::CheckConnectionClose(const HTTPRequest* request, const HTTPResponse& response) const
{
  if (!request)
    return true;
  return String::IsCloseToken(request->GetFirstHeaderValueOf("connection")) ||
         String::IsCloseToken(response.GetFirstHeaderValueOf("connection"));
}

void Server::QueueResponse(EpollManager& mgr, ConnectionIterator it, HTTPResponse resp, bool closeAfter)
{
  auto& [fd, connection] = *it;

  const bool wasEmpty = connection.outq.empty();
  connection.outq.push_back(HTTP::wire::SerializeResponse(resp));

  // If any queued response needs close, we close after we drain the queue.
  connection.closeAfterSend = connection.closeAfterSend || closeAfter;

  if (wasEmpty)
  {
    connection.sent = 0;
    mgr.ModifyFd(fd, EPOLLIN | EPOLLOUT | EPOLLRDHUP | EPOLLERR | EPOLLHUP,
                 [this](EpollManager& mgr, const epoll_event& event)
                 {
                   // either a unified handler OR call both conditionally
                   if (event.events & EPOLLIN)
                     HandleRequest(mgr, event);
                   if (event.events & EPOLLOUT)
                     HandleResponse(mgr, event);
                 });
  }
}

void Server::QueueError(EpollManager& mgr, ConnectionIterator it, ValidationResult result)
{
  HTTPResponse response;
  response.SetStatus(HTTP::ToHTTPStatus(result));

  std::string body = std::string(response.GetReason()) + "\n";
  response.SetHeader("Content-Type", "text/plain");
  response.SetBody(body);

  // close on error (especially 400/501)
  QueueResponse(mgr, it, std::move(response), true);
}

HTTPResponse Server::DispatchRequest(const HTTPRequest& req)
{
  HTTPResponse response;
  if (req.GetMethodString() != "GET")
  {
    response.SetStatus(HTTP::Status::NOT_IMPLEMENTED);
    response.SetHeader("Content-Type", "text/plain");
    response.SetBody("Method Not Implemented\n");
    return response;
  }
  response.SetStatus(HTTP::Status::OK);
  response.SetHeader("Content-Type", "text/plain");
  response.SetBody("Success\n");
  return response;
}

void Server::HandleRequest(EpollManager& manager, const epoll_event& event)
{
  ConnectionIterator it = connections_.find(event.data.fd);
  if (it == connections_.end())
    return;

  auto& [client_fd, connection] = *it;

  if (event.events & EPOLLERR)
    return CloseConnection(manager, it);

  // mark peerClosed on HUP/RDHUP but don't close now if we might still send
  if (event.events & (EPOLLHUP | EPOLLRDHUP))
    connection.peerClosed = true;

  std::string msg;
  const ReadResult rr = ReadOnce(connection, msg, client_fd);

  if (rr == ReadResult::Closed)
  {
    connection.peerClosed = true;
    if (connection.outq.empty())
      return CloseConnection(manager, it);
    return;  // let EPOLLOUT flush
  }
  if (rr == ReadResult::Fatal)
    return CloseConnection(manager, it);
  if (rr == ReadResult::Empty)
    return;

  Logger::Log(LogLevel::LDEBUG, "Server {}: Received {} bytes from client {}", socket_, msg.size(), client_fd);

  std::string_view in = msg;

  while (true)
  {
    HTTPParser::ParseResult result = connection.parser.Parse(in);
    in = {};

    if (result == HTTPParser::ParseResult::NeedMoreData)
      return;

    if (result == HTTPParser::ParseResult::Error)
    {
      Logger::Log(LogLevel::ERROR, "Server {}: Bad request from client {} - Parser error", socket_, client_fd);
      QueueError(manager, it, ValidationResult::BadRequest);
      connection.closeAfterSend = true;  // parser error: close
      return;
    }

    if (result == HTTPParser::ParseResult::HeadersDone)
    {
      // HandleHeadersDone now only validates + sets body mode.
      // It also resets parser on validation error, letting us continue draining.
      const bool ok = HandleHeadersDone(manager, it, connection, client_fd);
      if (!ok)
        return;
      continue;
    }

    // Done: full request
    HTTPRequest req = connection.parser.TakeRequest();
    connection.parser.ResetNextRequest();

    HTTPResponse resp = DispatchRequest(req);

    const bool closeAfter = CheckConnectionClose(&req, resp);
    QueueResponse(manager, it, std::move(resp), closeAfter);

    if (closeAfter)
      connection.closeAfterSend = true;

    // Keep looping to drain buffered pipelined requests.
    // We'll stop naturally on NeedMoreData.
  }
}

void Server::FinishResponse(EpollManager& mgr, ConnectionIterator it)
{
  auto& [client_fd, connection] = *it;

  connection.request.reset();
  connection.response.reset();

  if (!connection.outq.empty())
  {
    mgr.ModifyFd(client_fd, EPOLLIN | EPOLLOUT | EPOLLRDHUP | EPOLLERR | EPOLLHUP,
                 [this](EpollManager& m, const epoll_event& ev)
                 {
                   if (ev.events & EPOLLIN)
                     HandleRequest(m, ev);
                   if (ev.events & EPOLLOUT)
                     HandleResponse(m, ev);
                 });
    return;
  }

  if (connection.closeAfterSend || connection.peerClosed)
    return CloseConnection(mgr, it);

  mgr.ModifyFd(client_fd, EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP,
               [this](EpollManager& m, const epoll_event& ev)
               {
                 HandleRequest(m, ev);
               });
}

void Server::HandleResponse(EpollManager& manager, const epoll_event& event)
{
  ConnectionIterator it = connections_.find(event.data.fd);
  if (it == connections_.end())
    return;

  auto& [client_fd, connection] = *it;

  if (event.events & EPOLLERR)
    return CloseConnection(manager, it);

  if ((event.events & (EPOLLHUP | EPOLLRDHUP)) != 0)
    connection.peerClosed = true;

  if (connection.outq.empty())
    return FinishResponse(manager, it);

  const std::string& out = connection.outq.front();

  // If fully sent current front item, pop and continue finishing.
  if (connection.sent >= out.size())
  {
    connection.outq.pop_front();
    connection.sent = 0;
    return FinishResponse(manager, it);
  }

  std::string_view slice(out.data() + connection.sent, out.size() - connection.sent);
  std::size_t leftover = 0;
  const ssize_t ret = connection.socket.Send(slice, leftover);

  if (ret < 0)
    return CloseConnection(manager, it);

  if (ret == 0)
    return;

  connection.sent += static_cast<std::size_t>(ret);

  if (connection.sent >= out.size())
  {
    connection.outq.pop_front();
    connection.sent = 0;
    return FinishResponse(manager, it);
  }
}

void Server::Connection::Clear(void)
{
  request.reset();
  socket.Reset();
  parser.Reset();
}
