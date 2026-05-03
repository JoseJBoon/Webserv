/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:08:02 by bewong        #+#    #+#                 */
/*   Updated: 2026/05/03 17:28:06 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Server.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>

#include <cassert>
#include <chrono>
#include <cstdint>
#include <optional>

#include "Connection.hpp"
#include "ConnectionRegistry.hpp"
#include "EpollManager.hpp"
#include "Logger.hpp"
#include "RequestContext.hpp"
#include "cgi/CGIProcess.hpp"
#include "cgi/CGIResponse.hpp"
#include "config/ServerRegistry.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"
#include "string.hpp"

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
  Logger::Log(LogLevel::INFO, "Server <{}> constructed...", socket_);
}

Server::~Server(void)
{
  Logger::Log(LogLevel::INFO, "Server <{}> shutting down with {} active connections", socket_,
              connectionRegistry_.ConnectionCount());
}

bool Server::RegisterFD(EpollManager& manager)
{
  EpollManager::Result result = manager.AddFd(static_cast<int>(socket_), EPOLLIN | EPOLLERR,
                                              [this](EpollManager& manager2, const struct epoll_event& event)
                                              {
                                                this->Accept(manager2, event);
                                              });

  if (result != EpollManager::Result::kOk)
  {
    Logger::Log(LogLevel::ERROR, "Server <{}> failed to register: {}", socket_, EpollManager::ToString(result));
    return false;
  }

  Logger::Log(LogLevel::INFO, "Server <{}> callback registered...", socket_);
  return true;
}

void Server::Accept(EpollManager& manager, const struct epoll_event& event)
{
  if ((event.events & EPOLLERR) == EPOLLERR)
  {
    Logger::Log(LogLevel::ERROR, "Server <{}> socket error", socket_);
    manager.RemoveFd(socket_.GetFD());
    return;
  }

  auto connectionCallback = [this](EpollManager& manager, const struct epoll_event& event)
  {
    HandleConnection(manager, event);
  };

  auto timerCallback = [this](EpollManager& manager, const struct epoll_event& event)
  {
    HandleTimeout(manager, event);
  };

  const int max_accept = 100;
  for (int i = 0; i < max_accept; ++i)
  {
    Socket client{socket_.Accept4(SOCK_NONBLOCK)};
    if (client.GetFD() == -1)
      break;

    const int clientFd = client.GetFD();
    ConnectionRegistry::ConnectionData* connectionData = connectionRegistry_.CreateConnection(std::move(client));
    if (connectionData == nullptr)
    {
      Logger::Log(LogLevel::CRITICAL, "Server <{}>: Failed to create the connection {}!", socket_, clientFd);
      continue;
    }

    EpollManager::Result addResult =
        manager.AddFd(clientFd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN, connectionCallback);
    if (addResult != EpollManager::Result::kOk)
    {
      Logger::Log(LogLevel::ERROR, "Server <{}> unable to register client <{}> into epoll: {}. Dropping connection!",
                  socket_, clientFd, EpollManager::ToString(addResult));
      connectionRegistry_.EraseConnection(clientFd);
      continue;
    }

    const TimerFD& timer = connectionData->timerData.timer_;
    addResult = manager.AddFd(timer.GetFD(), EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN, timerCallback);
    if (addResult != EpollManager::Result::kOk)
    {
      Logger::Log(LogLevel::ERROR, "Server <{}> unable to register timer <{}> into epoll: {}. Dropping connection!",
                  socket_, clientFd, EpollManager::ToString(addResult));
      manager.RemoveFd(clientFd);
      connectionRegistry_.EraseConnection(clientFd);
      continue;
    }

    Logger::Log(LogLevel::INFO, "Server <{}> accepted client connection <{}>", socket_, clientFd);
  }
}

void Server::HandleConnection(EpollManager& manager, const epoll_event& event)
{
  ConnectionRegistry::ConnectionData* connectionData = connectionRegistry_.FindConnection(event.data.fd);
  assert(connectionData != nullptr && "Server could not find the connection!");

  const int connectionFd = event.data.fd;
  Connection& connection = connectionData->connection;

  if (event.events & (EPOLLHUP | EPOLLRDHUP))
  {
    connection.SetPeerClosed(true);
    if (!connection.HasPendingOutput() && !(event.events & (EPOLLIN | EPOLLOUT)))
    {
      Logger::Log(LogLevel::INFO, "Server <{}>: Closing connection with <{}>", socket_, connection.GetSocket());
      CloseConnection(manager, *connectionData);
      return;
    }
  }

  RequestContext requestContext{ipPort_,
                                router_,
                                serverRegistry_,
                                sessionManager_,
                                connectionRegistry_,
                                manager,
                                [this](EpollManager& manager, const epoll_event& event)
                                {
                                  HandleCGI(manager, event);
                                }};

  Connection::State connectionState =
      (event.events & EPOLLERR) == 0 ? Connection::State::kKeepAlive : Connection::State::kError;
  if (event.events & EPOLLIN && connectionState == Connection::State::kKeepAlive)
  {
    connectionState = connection.HandleRequest(requestContext);
  }
  if (event.events & EPOLLOUT && connectionState == Connection::State::kKeepAlive)
  {
    connectionState = connection.HandleResponse();
  }

  if (connectionState == Connection::State::kError)
  {
    Logger::Log(LogLevel::INFO, "Server <{}>: Internal server error: Connection closed with client <{}>", socket_,
                connection.GetSocket());
    CloseConnection(manager, *connectionData);
  }
  else if (connectionState == Connection::State::kClose)
  {
    Logger::Log(LogLevel::INFO, "Server <{}>: Connection closed with client <{}>", socket_, connection.GetSocket());
    CloseConnection(manager, *connectionData);
  }
  else
  {
    uint32_t pollEvents = EPOLLERR | EPOLLHUP | EPOLLRDHUP;
    if (connection.HasPendingOutput())
    {
      pollEvents |= EPOLLOUT;
    }
    if (!connection.HasPauseReading())
    {
      pollEvents |= EPOLLIN;
    }
    EpollManager::Result modResult = manager.ModifyFd(connectionFd, pollEvents);
    if (modResult != EpollManager::Result::kOk)
    {
      Logger::Log(LogLevel::ERROR, "Server <{}>: failed to update epoll events for client <{}>: {}", socket_,
                  connectionFd, EpollManager::ToString(modResult));
      CloseConnection(manager, *connectionData);
      return;
    }
  }
}

void Server::HandleCGI(EpollManager& manager, const epoll_event& event)
{
  using CGIState = cgi::CGIProcess::CGIState;
  using ReturnState = cgi::CGIProcess::ReturnState;

  const int cgiFd = event.data.fd;
  cgi::CGIProcess* process = connectionRegistry_.FindCGIProcess(cgiFd);
  assert(process != nullptr && "Server could not find the cgi process");

  ConnectionRegistry::ConnectionData* connectionData = connectionRegistry_.FindConnection(cgiFd);
  assert(connectionData != nullptr && "Server could not find the associated connection");
  Connection& connection = connectionData->connection;

  RequestContext requestContext{process->GetRequest().GetIpPortServer(),
                                router_,
                                serverRegistry_,
                                sessionManager_,
                                connectionRegistry_,
                                manager,
                                [this](EpollManager& manager, const epoll_event& event)
                                {
                                  HandleCGI(manager, event);
                                }};

  if (event.events & EPOLLERR)
  {
    connection.UpdateCgiErrorResponse(cgiFd, process->GetRequest(), requestContext);
    connectionRegistry_.EraseCgiProcess(cgiFd);
    manager.RemoveFd(cgiFd);
    return;
  }

  if (event.events & EPOLLOUT)
  {
    switch (process->SendRequest())
    {
      case ReturnState::kFail:
        connection.UpdateCgiErrorResponse(cgiFd, process->GetRequest(), requestContext);
        [[fallthrough]];
      case ReturnState::kDone:
        manager.ModifyFd(cgiFd, EPOLLERR | EPOLLHUP | EPOLLRDHUP | EPOLLIN);
        break;
      case ReturnState::kOk:
        break;
    }
  }

  if (event.events & EPOLLIN)
  {
    switch (process->AwaitResponse())
    {
      case ReturnState::kFail:
        connection.UpdateCgiErrorResponse(cgiFd, process->GetRequest(), requestContext);
        manager.ModifyFd(cgiFd, EPOLLERR | EPOLLHUP | EPOLLRDHUP);
        break;
      case ReturnState::kDone:
      {
        std::optional<cgi::CGIResponse> cgiResponse = process->ParseCGIResponse();
        if (!cgiResponse.has_value())
        {
          connection.UpdateCgiErrorResponse(cgiFd, process->GetRequest(), requestContext);
        }
        else
        {
          std::optional<std::string> localTarget = cgiResponse->LocalRedirectTarget();
          if (localTarget.has_value())
          {
            const int newCgiFd = connection.RedirectCgiResponse(cgiFd, *localTarget,
                                                                process->GetRequest().GetHostname(), requestContext);
            if (newCgiFd != cgiFd)
            {
              auto& processTimestamps = connectionData->timerData.processTimestamps_;
              processTimestamps.at(newCgiFd) = processTimestamps.at(cgiFd);
            }
          }
          else
          {
            connection.UpdateCgiResponse(cgiFd, *cgiResponse);
          }
          manager.ModifyFd(cgiFd, EPOLLERR | EPOLLHUP | EPOLLRDHUP);
        }
        break;
      }
      case ReturnState::kOk:
        break;
    }
  }

  switch (process->GetState())
  {
    case CGIState::kNone:
    case CGIState::kRunning:
      break;
    case CGIState::kWaitPid:
      if (process->WaitPid() == ReturnState::kOk)
      {
        break;
      }
      [[fallthrough]];
    case CGIState::kComplete:
    case CGIState::kError:
      manager.RemoveFd(cgiFd);
      connectionRegistry_.EraseCgiProcess(cgiFd);
      break;
    case CGIState::kIsChild:
      assert(false && "HandleCGI: Child process should not be registered in epoll");
      break;
  }
}

void Server::HandleTimeout(EpollManager& manager, const epoll_event& event)
{
  namespace chrono = std::chrono;
  using steady_clock = chrono::steady_clock;
  using steady_point = chrono::time_point<steady_clock>;
  using CGIState = cgi::CGIProcess::CGIState;

  const int& timerFd = event.data.fd;
  ConnectionRegistry::ConnectionData* connectionData = connectionRegistry_.FindConnection(timerFd);
  assert(connectionData != nullptr && "HandleTimeout: could not find the associated connection");

  Connection& connection = connectionData->connection;
  if (event.events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
  {
    Logger::Log(LogLevel::ERROR, "Server <{}>: Connection <{}> dropped: timerfd error", socket_,
                connection.GetSocket());
    CloseConnection(manager, *connectionData);
    return;
  }

  const steady_point now = steady_clock::now();
  ConnectionRegistry::TimerData& timerData = connectionData->timerData;
  if (chrono::duration_cast<chrono::milliseconds>(now - timerData.connectionTimestamp_).count() >
      timerData.kConnectionTimeOut)
  {
    Logger::Log(LogLevel::INFO, "Server <{}>: Connection <{}> time-out occurred", socket_, connection.GetSocket());
    CloseConnection(manager, *connectionData);
    return;
  }

  RequestContext requestContext{ipPort_,
                                router_,
                                serverRegistry_,
                                sessionManager_,
                                connectionRegistry_,
                                manager,
                                [this](EpollManager& manager, const epoll_event& event)
                                {
                                  HandleCGI(manager, event);
                                }};

  std::map<int, steady_point>& processTimestamps = timerData.processTimestamps_;
  for (auto it{processTimestamps.begin()}; it != processTimestamps.end();)
  {
    const int cgiFd = it->first;
    const steady_point& timestamp = it->second;
    if (chrono::duration_cast<chrono::milliseconds>(now - timestamp).count() > timerData.kProcessTimeOut)
    {
      cgi::CGIProcess* process = connectionRegistry_.FindCGIProcess(cgiFd);
      assert(process != nullptr && "HandleTimeout: cgi process not found");

      switch (process->GetState())
      {
        case CGIState::kRunning:
          connection.UpdateCgiErrorResponse(cgiFd, process->GetRequest(), requestContext);
          Logger::Log(LogLevel::INFO, "Server <{}>: cgi process {} time-out occurred at while running", socket_, cgiFd);
          break;
        case CGIState::kWaitPid:
          process->WaitPid();
          [[fallthrough]];
        case CGIState::kComplete:
        case CGIState::kError:
          [[fallthrough]];
        default:
          Logger::Log(LogLevel::INFO, "Server <{}>: process {} time-out occurred at closing ({})", socket_, cgiFd,
                      static_cast<int>(process->GetState()));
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

void Server::CloseConnection(EpollManager& manager, ConnectionRegistry::ConnectionData& connectionData)
{
  const int connectionFd = connectionData.connection.GetSocket().GetFD();
  const int timerFd = connectionData.timerData.timer_.GetFD();
  const auto& processes = connectionData.processes;

  EpollManager::Result removeResult = manager.RemoveFd(timerFd);
  if (removeResult != EpollManager::Result::kOk)
  {
    Logger::Log(LogLevel::WARNING, "Server <{}>: failed to remove timer <{}> from epoll: {}", socket_, timerFd,
                EpollManager::ToString(removeResult));
  }

  for (const auto& process : processes)
  {
    removeResult = manager.RemoveFd(process.first);
    if (removeResult != EpollManager::Result::kOk)
    {
      Logger::Log(LogLevel::WARNING, "Server <{}>: failed to remove cgi socket <{}> from epoll: {}", socket_,
                  process.first, EpollManager::ToString(removeResult));
    }
  }

  removeResult = manager.RemoveFd(connectionFd);
  if (removeResult != EpollManager::Result::kOk)
  {
    Logger::Log(LogLevel::WARNING, "Server <{}>: failed to remove client <{}> from epoll: {}", socket_, connectionFd,
                EpollManager::ToString(removeResult));
  }
  connectionRegistry_.EraseConnection(connectionFd);
}
