/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:08:02 by bewong        #+#    #+#                 */
/*   Updated: 2026/03/17 15:46:37 by jboon         ########   odam.nl         */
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
#include "io/Socket.hpp"
#include "string.hpp"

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

    auto [it, inserted] = connections_.emplace(client.GetFD(), Connection{client});
    if (!inserted)
    {
      Logger::Log(LogLevel::CRITICAL, "Server <{}>: duplicate client <{}> found! Dropped the connection...", socket_, client);
      connections_.erase(it);
      continue ;
    }

    try
    {
      auto callback = [this](EpollManager& manager, const struct epoll_event& event)
      {
        HandleConnection(manager, event);
      };

      manager.AddFd(client.GetFD(), EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN | EPOLLOUT, callback);
      Logger::Log(LogLevel::INFO, "Server <{}> accepted client connection <{}>", socket_, client);
    }
    catch (const std::exception& ex)
    {
      connections_.erase(it);
      Logger::Log(LogLevel::ERROR,
                  "Server <{}> unable to register the client <{}> into the poll: {}. Dropping the connection!", socket_,
                  client, ex.what());
    }
  }
}

void Server::HandleConnection(EpollManager& manager, const struct epoll_event& event)
{
  ConnectionIterator it = connections_.find(event.data.fd);
  if (it == connections_.end())
  {
    return;
  }
  auto& [fd, connection] = *it;

  Connection::State connection_state = Connection::State::Open;
  if (event.events & (EPOLLHUP | EPOLLRDHUP))
  {
    connection.SetPeerClosed(true);
  }

  if (event.events & EPOLLIN)
  {
    connection_state = connection.HandleRequest(sessionManager_);
    Logger::Log(LogLevel::LDEBUG, "state after read: {}", static_cast<int>(connection_state));
  }
  if (event.events & EPOLLOUT)
  {
    connection_state = connection.HandleResponse();
    Logger::Log(LogLevel::LDEBUG, "state after send: {}", static_cast<int>(connection_state));
  }

  if (event.events == EPOLLERR || connection_state == Connection::State::Close)
  {
    Logger::Log(LogLevel::INFO, "Server <{}> closing connection <{}>", socket_, connection.GetSocket());
    manager.RemoveFd(fd);
    connections_.erase(it);
    return;
  }
}
