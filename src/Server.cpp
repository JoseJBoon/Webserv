/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:08:02 by bewong        #+#    #+#                 */
/*   Updated: 2026/03/24 16:58:19 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Server.hpp"

#include <sys/epoll.h>

#include <cassert>
#include <cstring>
#include <string_view>

#include "Connection.hpp"
#include "EpollManager.hpp"
#include "Logger.hpp"
#include "exception/ServerException.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPStatus.hpp"
#include "http/HTTPUtils.hpp"
#include "http/HTTPValidator.hpp"
#include "http/SessionManager.hpp"
#include "http/HTTPCookie.hpp"
#include "io/Socket.hpp"
#include "string.hpp"
#include "router/Router.hpp"
#include "router/HTTPRouteView.hpp"

void Server::SetRoutes(std::vector<HTTPRouteView> routes, HTTPRouteView serverRoute)
{
  router_.SetRoutes(std::move(routes), std::move(serverRoute));
}

/******************************************** Epoll Callbacks *********************************************************/

void Server::EnableEvents(EpollManager& manager, int fd, bool wantWrite)
{
  uint32_t events = EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLHUP;
  if (wantWrite)
    events |= EPOLLOUT;

  manager.ModifyFd(fd, events,
                   [this](EpollManager& m, const epoll_event& ev)
                   {
                     if ((ev.events & (EPOLLHUP | EPOLLRDHUP)) && !(ev.events & (EPOLLIN | EPOLLOUT)))
                       HandleHangupOnly(m, ev);

                     if (ev.events & EPOLLIN)
                       HandleConnection(m, ev);

                     if (ev.events & EPOLLOUT)
                       HandleConnection(m, ev);
                   });
}

bool Server::CheckEvents(EpollManager& manager, const epoll_event& event, ConnectionIterator& it)
{
  it = connections_.find(event.data.fd);
  if (it == connections_.end())
    return false;

  Connection& c = it->second;

  if (event.events & EPOLLERR)
  {
    CloseConnection(manager, it);
    return false;
  }

  if (event.events & (EPOLLHUP | EPOLLRDHUP))
    c.SetPeerClosed(true);

  return true;
}

void Server::HandleHangupOnly(EpollManager& manager, const epoll_event& event)
{
  ConnectionIterator it = connections_.find(event.data.fd);
  if (it == connections_.end())
    return;

  Connection& c = it->second;
  c.SetPeerClosed(true);

  // close immediately only if nothing is queued to flush
  if (!c.HasPendingOutput())
    CloseConnection(manager, it);
}
/******************************************** Server Lifecycle ********************************************************/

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
  if ((event.events & EPOLLERR) == EPOLLERR)
  {
    manager.RemoveFd(socket_.GetFD());
    throw ServerException("Server", "broken socket");
  }

  const int max_accept = 100;
  for (int i = 0; i < max_accept; ++i)
  {
    Socket client{socket_.Accept4(SOCK_NONBLOCK)};
    if (client.GetFD() == -1)
      break;

    const int client_fd = client.GetFD();

    auto [it, inserted] = connections_.emplace(client_fd, Connection{std::move(client), router_});
    if (!inserted)
    {
      Logger::Log(LogLevel::CRITICAL, "Server <{}>: duplicate client <{}> found! Dropped the connection...", socket_,
                  client_fd);
      connections_.erase(it);
      continue;
    }

    try
    {
      auto callback = [this](EpollManager& manager, const struct epoll_event& event)
      {
        HandleConnection(manager, event);
      };

      manager.AddFd(client_fd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN, callback);
      Logger::Log(LogLevel::INFO, "Server <{}> accepted client connection <{}>", socket_, client_fd);
    }
    catch (const std::exception& ex)
    {
      connections_.erase(it);
      Logger::Log(LogLevel::ERROR,
                  "Server <{}> unable to register the client <{}> into the poll: {}. Dropping the connection!", socket_,
                  client_fd, ex.what());
    }
  }
}

void Server::HandleConnection(EpollManager& manager, const epoll_event& event)
{
  ConnectionIterator it;
  if (!CheckEvents(manager, event, it))
    return;

  Connection& connection = it->second;
  Connection::State state = Connection::State::kKeepAlive;

  if (event.events & EPOLLIN)
    state = connection.HandleRequest(sessionManager_);

  if ((event.events & EPOLLOUT) && state == Connection::State::kKeepAlive)
    state = connection.HandleResponse();

  if (state == Connection::State::kError || state == Connection::State::kClose)
  {
    CloseConnection(manager, it);
    return;
  }

  EnableEvents(manager, it->first, connection.WantsWrite());
}

void Server::CloseConnection(EpollManager& manager, ConnectionIterator connection)
{
  manager.RemoveFd(connection->first);
  connections_.erase(connection);
}
