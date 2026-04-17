/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:08:02 by bewong        #+#    #+#                 */
/*   Updated: 2026/04/02 12:40:32 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Server.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>

#include <cassert>

#include "Connection.hpp"
#include "ConnectionRegistry.hpp"
#include "EpollManager.hpp"
#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGIProcess.hpp"
#include "config/ServerRegistry.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"
#include "string.hpp"

/******************************************** Server Lifecycle ********************************************************/

Server::Server(const IpPort& ipPort, Socket::Type type, const ServerRegistry& serverRegistry)
    : ipPort_(ipPort),
      socket_(Socket::CreateSocket(ipPort.ip.c_str(), ipPort.port.c_str(), AI_PASSIVE, type)),
      serverRegistry_(serverRegistry)
{
  const int yes{1};
  const int no{0};

  socket_.SetNonBlocking(true);
  socket_.SetSockOpt(SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
  if (type == Socket::Type::kIPv6)
  {
    socket_.SetSockOpt(IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));  // enable dual stack socket
  }
  socket_.Bind();
  socket_.Listen(SOMAXCONN);
  Logger::Log(LogLevel::INFO, "Server <{}> bound and is listening...", socket_);
}

Server::~Server(void)
{
  Logger::Log(LogLevel::INFO, "Server <{}> shutting down with {} active connections", socket_,
              connectionRegistry_.ConnectionCount());
}

void Server::RegisterFD(EpollManager& manager)
{
  manager.AddFd(static_cast<int>(socket_), EPOLLIN | EPOLLERR,
                [this](EpollManager& manager2, const struct epoll_event& event)
                {
                  this->Accept(manager2, event);
                });
  Logger::Log(LogLevel::INFO, "Server <{}> registered...", socket_);
}

void Server::Accept(EpollManager& manager, const struct epoll_event& event)
{
  if ((event.events & EPOLLERR) == EPOLLERR)
  {
    manager.RemoveFd(socket_.GetFD());
    Logger::Log(LogLevel::ERROR, "Server <{}>: Broken socket!", socket_);
    return;
  }

  const int max_accept = 100;
  for (int i = 0; i < max_accept; ++i)
  {
    Socket client{socket_.Accept4(SOCK_NONBLOCK)};
    if (client.GetFD() == -1)
      break;

    const int client_fd = client.GetFD();
    auto connection = connectionRegistry_.CreateConnection(std::move(client));
    if (!connection.HasValue())
    {
      Logger::Log(LogLevel::CRITICAL, "Server <{}>: Dropped connection <{}>: Failed to register!", socket_, client_fd);
      continue;
    }

    auto callback = [this](EpollManager& manager, const struct epoll_event& event)
    {
      HandleConnection(manager, event);
    };

    auto timerCallback = [this](EpollManager& manager, const struct epoll_event& event)
    {
      HandleTimeout(manager, event);
    };

    const TimerFD& timer = connection.GetValue()->second.timerData.timer_;
    manager.AddFd(client_fd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN, callback);
    manager.AddFd(timer.GetFD(), EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN, timerCallback);
    Logger::Log(LogLevel::INFO, "Server <{}> accepted client connection <{}>", socket_, client_fd);
  }
}

void Server::RegisterCGIProcesses(EpollManager& manager, ConnectionRegistry::iterator connectionIterator,
                                  std::vector<cgi::CGIProcess>& processes)
{
  auto callback = [this](EpollManager& manager, const epoll_event& event)
  {
    HandleCGI(manager, event);
  };

  for (auto& process : processes)
  {
    manager.AddFd(process.GetSocket().GetFD(), EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN | EPOLLOUT, callback);
    connectionRegistry_.EmplaceCGIProcess(connectionIterator, std::move(process));
  }
}

void Server::HandleConnection(EpollManager& manager, const epoll_event& event)
{
  auto it = connectionRegistry_.FindConnection(event.data.fd);
  assert(it.has_value() && "Server could not find the connection!");

  const int fd = it.value()->first;
  Connection& connection = it.value()->second.connection;

  if (event.events & (EPOLLHUP | EPOLLRDHUP))
  {
    connection.SetPeerClosed(true);
    if (!connection.HasPendingOutput() && !(event.events & (EPOLLIN | EPOLLOUT)))
    {
      Logger::Log(LogLevel::INFO, "Server <{}>: Closing connection with <{}>", socket_, connection.GetSocket());
      CloseConnection(manager, *it);
      return;
    }
  }

  Connection::State connectionState =
      (event.events & EPOLLERR) == 0 ? Connection::State::kKeepAlive : Connection::State::kError;
  if (event.events & EPOLLIN && connectionState == Connection::State::kKeepAlive)
  {
    auto connectionResult = connection.HandleRequest(ipPort_, router_, serverRegistry_, sessionManager_);
    connectionState = connectionResult.first;
    RegisterCGIProcesses(manager, *it, connectionResult.second);
  }
  if (event.events & EPOLLOUT && connectionState == Connection::State::kKeepAlive)
  {
    connectionState = connection.HandleResponse();
  }

  if (connection.HasPendingOutput())
  {
    manager.ModifyFd(fd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN | EPOLLOUT);
  }
  else
  {
    manager.ModifyFd(fd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN);
  }

  if (connectionState == Connection::State::kError)
  {
    Logger::Log(LogLevel::INFO, "Server <{}>: Internal server error: Connection closed with client <{}>", socket_,
                connection.GetSocket());
    CloseConnection(manager, *it);
  }

  if (connectionState == Connection::State::kClose)
  {
    Logger::Log(LogLevel::INFO, "Server <{}>: Connection closed with client <{}>", socket_, connection.GetSocket());
    CloseConnection(manager, *it);
  }
}

void Server::HandleCGI(EpollManager& manager, const epoll_event& event)
{
  // TODO: Implementation missing!
  (void)manager;
  (void)event;
}

void Server::HandleTimeout(EpollManager& manager, const epoll_event& event)
{
  // TODO: Implementation missing!
  (void)manager;
  (void)event;
}

void Server::CloseConnection(EpollManager& manager, ConnectionRegistry::iterator it)
{
  const int fd = it->first;
  ConnectionRegistry::ConnectionData& connectionData = it->second;

  manager.RemoveFd(fd);
  // TODO: Don't erase yet... check for active cgi processes
  manager.RemoveFd(connectionData.timerData.timer_.GetFD());
  connectionRegistry_.EraseConnection(it);
}
