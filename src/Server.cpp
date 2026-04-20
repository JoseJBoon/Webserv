/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:08:02 by bewong        #+#    #+#                 */
/*   Updated: 2026/04/19 21:30:43 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Server.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>

#include <cassert>
#include <chrono>
#include <cstdint>
#include <map>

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
    auto connectionIterator = connectionRegistry_.CreateConnection(std::move(client));
    if (!connectionIterator.HasValue())
    {
      Logger::Log(LogLevel::CRITICAL, "Server <{}>: Failed to create the connection {}!", socket_, client_fd);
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

    const TimerFD& timer = connectionIterator.GetValue()->second.timerData.timer_;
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

  const uint32_t events = EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN;
  for (auto& process : processes)
  {
    if (process.GetState() == cgi::CGIProcess::CGIState::kSendRequest)
    {
      manager.AddFd(process.GetSocket().GetFD(), events | EPOLLOUT, callback);
    }
    else
    {
      manager.AddFd(process.GetSocket().GetFD(), events, callback);
    }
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

std::string EventToString(uint32_t event)
{
  std::string str;
  if (event & EPOLLERR)
  {
    str.append("EPOLLERR, ");
  }
  if (event & EPOLLHUP)
  {
    str.append("EPOLLHUP, ");
  }
  if (event & EPOLLRDHUP)
  {
    str.append("EPOLLRDHUP, ");
  }
  if (event & EPOLLIN)
  {
    str.append("EPOLLIN, ");
  }
  if (event & EPOLLOUT)
  {
    str.append("EPOLLOUT, ");
  }
  str.resize(str.length() - 2);
  return str;
}

void Server::HandleCGI(EpollManager& manager, const epoll_event& event)
{
  using CGIState = cgi::CGIProcess::CGIState;

  const int cgiFd = event.data.fd;
  auto cgiIterator = connectionRegistry_.FindCGIProcess(cgiFd);
  assert(cgiIterator.has_value() && "Server could not find the cgi process");

  auto connectionIterator = connectionRegistry_.FindConnection(cgiFd);
  assert(cgiIterator.has_value() && "Server could not find the associated connection");
  Connection& connection = connectionIterator.value()->second.connection;

  Logger::Log(LogLevel::LDEBUG, "{} => {}", cgiFd, EventToString(event.events));

  if (event.events & EPOLLERR)
  {
    connection.UpdateCgiErrorResponse(cgiFd);
    manager.RemoveFd(cgiFd);
    connectionRegistry_.EraseCgiProcess(cgiFd);
    return;
  }

  cgi::CGIProcess& process = cgiIterator.value()->second;
  if (event.events & EPOLLOUT && process.SendRequest() != CGIState::kSendRequest)
  {
    if (process.GetState() == CGIState::kError)
    {
      connection.UpdateCgiErrorResponse(cgiFd);
    }
    manager.ModifyFd(cgiFd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN);
  }
  if (event.events & EPOLLIN && process.AwaitResponse() != CGIState::kAwaitResponse)
  {
    if (process.GetState() == CGIState::kError)
    {
      connection.UpdateCgiErrorResponse(cgiFd);
    }
    else
    {
      Logger::Log(LogLevel::LDEBUG, "+={}=+", process.GetResponse().SerializeAsHttp());
      connection.UpdateCgiResponse(cgiFd, process.GetResponse(), false);
    }
    manager.ModifyFd(cgiFd, EPOLLERR | EPOLLHUP | EPOLLRDHUP);
  }

  // TODO: DOUBLE MANAGER REMOVE FD HAPPENING!!!!!
  if (process.GetState() == CGIState::kWaitPid /*&& process.WaitPid() == CGIState::kWaitPid*/)
  {
    process.WaitPid();  // if not done; let the timeout process clean it up
  }

  if (process.GetState() == CGIState::kComplete)
  {
    manager.RemoveFd(cgiFd);
    connectionRegistry_.EraseCgiProcess(cgiFd);
  }
  else if (process.GetState() == CGIState::kError)
  {
    manager.RemoveFd(cgiFd);
    connectionRegistry_.EraseCgiProcess(cgiFd);
  }
}

void Server::HandleTimeout(EpollManager& manager, const epoll_event& event)
{
  namespace chrono = std::chrono;
  using steady_clock = chrono::steady_clock;
  using steady_point = chrono::time_point<steady_clock>;
  using CGIState = cgi::CGIProcess::CGIState;

  const int& timerFd = event.data.fd;
  auto connectionIterator = connectionRegistry_.FindConnection(timerFd);
  assert(connectionIterator.has_value() && "HandleTimeout: could not find the associated connection");

  Connection& connection = connectionIterator.value()->second.connection;
  if (event.events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
  {
    Logger::Log(LogLevel::ERROR, "Server <{}>: Connection <{}> dropped: timerfd error", socket_,
                connection.GetSocket());
    CloseConnection(manager, *connectionIterator);
  }

  const steady_point now = steady_clock::now();
  ConnectionRegistry::TimerData& timerData = connectionIterator.value()->second.timerData;
  if (chrono::duration_cast<chrono::milliseconds>(now - timerData.connectionTimestamp_).count() >
      timerData.kConnectionTimeOut)
  {
    Logger::Log(LogLevel::INFO, "Server <{}>: Connection <{}> time-out occurred", socket_, connection.GetSocket());
    CloseConnection(manager, *connectionIterator);
    return;
  }

  std::map<int, steady_point>& processTimestamps = timerData.processTimestamps_;
  for (auto it{processTimestamps.begin()}; it != processTimestamps.end();)
  {
    auto& [cgiFd, timestamp] = *it;
    if (chrono::duration_cast<chrono::milliseconds>(now - timestamp).count() > timerData.kProcessTimeOut)
    {
      auto cgiIterator = connectionRegistry_.FindCGIProcess(cgiFd);
      assert(cgiIterator.has_value() && "HandleTimeout: cgi process not found");

      cgi::CGIProcess& process = cgiIterator.value()->second;
      switch (process.GetState())
      {
        case CGIState::kSendRequest:
        case CGIState::kAwaitResponse:
          connection.UpdateCgiErrorResponse(cgiFd);
          Logger::Log(LogLevel::INFO, "Server <{}>: cgi process {} time-out occurred at response phase", socket_,
                      cgiFd);
          break;
        case CGIState::kWaitPid:
          process.WaitPid();
          [[fallthrough]];
        case CGIState::kComplete:
        case CGIState::kError:
          [[fallthrough]];
        default:
          Logger::Log(LogLevel::INFO, "Server <{}>: process {} time-out occurred at closing ({})", socket_, cgiFd,
                      static_cast<int>(process.GetState()));
          break;
      }
      manager.RemoveFd(cgiFd);
      it = processTimestamps.erase(it);
      connectionRegistry_.EraseCgiProcess(cgiFd);
    }
    else
    {
      ++it;
    }
  }
}

void Server::CloseConnection(EpollManager& manager, ConnectionRegistry::iterator it)
{
  const int connectionFd = it->first;
  ConnectionRegistry::ConnectionData& connectionData = it->second;
  const auto& processes = connectionData.processes;

  manager.RemoveFd(connectionFd);
  manager.RemoveFd(connectionData.timerData.timer_.GetFD());
  for (const auto& process : processes)
  {
    manager.RemoveFd(process.first);
  }
  connectionRegistry_.EraseConnection(connectionFd);
}
