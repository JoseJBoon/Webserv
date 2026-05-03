/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.cpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/14 14:53:43 by jboon         #+#    #+#                 */
/*   Updated: 2026/05/03 17:20:38 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "ConnectionRegistry.hpp"

#include <cassert>

#include "Logger.hpp"
#include "cgi/CGIProcess.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"

ConnectionRegistry::ConnectionRegistry(void)
{
  connections_.reserve(1024);
  FdToConnection_.reserve(1024);
}

ConnectionRegistry::ConnectionData* ConnectionRegistry::CreateConnection(Socket&& socket)
{
  const int interval = 1;
  const int connectionFd = socket.GetFD();

  Expected<TimerFD, int> timer = TimerFD::CreateMonotonicClock(0, interval);
  if (!timer.HasValue())
  {
    Logger::Log(LogLevel::ERROR, "CreateConnection: Failed to create TimerFd for connection");
    return nullptr;
  }

  const int timerFd = timer->GetFD();
  auto [it, inserted] = connections_.emplace(
      connectionFd,
      ConnectionData{Connection{std::move(socket)}, {}, TimerData{timer.ExtractValue(), steady_clock::now(), {}}});
  if (!inserted)
  {
    Logger::Log(LogLevel::ERROR, "CreateConnection: Failed to emplace connection");
    connections_.erase(it);
    return nullptr;
  }

  auto [itFdToConnection, inserted2] = FdToConnection_.emplace(timerFd, connectionFd);
  if (!inserted2)
  {
    Logger::Log(LogLevel::ERROR, "CreateConnection: Failed to emplace timerFd to connectionFd");
    FdToConnection_.erase(itFdToConnection);
    connections_.erase(it);
    return nullptr;
  }
  return &it->second;
}

ConnectionRegistry::ConnectionData* ConnectionRegistry::FindConnection(int Fd)
{
  auto connectionIterator = connections_.find(Fd);
  if (connectionIterator != connections_.end())
  {
    return &connectionIterator->second;
  }
  auto iterator = FdToConnection_.find(Fd);
  if (iterator == FdToConnection_.end())
  {
    return nullptr;
  }
  connectionIterator = connections_.find(iterator->second);
  if (connectionIterator == connections_.end())
  {
    return nullptr;
  }
  return &connectionIterator->second;
}

bool ConnectionRegistry::EmplaceCGIProcess(ConnectionData& connectionData, cgi::CGIProcess&& process)
{
  const int connectionFd = connectionData.connection.GetSocket().GetFD();
  const int cgiFd = process.GetSocket().GetFD();

  auto& processes = connectionData.processes;
  TimerData& timerData = connectionData.timerData;
  if (processes.count(cgiFd) == 1)
  {
    Logger::Log(LogLevel::ERROR, "EmplaceCGIProcess: cgiFd {} already emplaced", cgiFd);
    return false;
  }

  // TODO: try_emplace
  timerData.processTimestamps_.emplace(cgiFd, steady_clock::now());
  FdToConnection_.emplace(cgiFd, connectionFd);
  processes.emplace(cgiFd, std::move(process));
  return true;
}

cgi::CGIProcess* ConnectionRegistry::FindCGIProcess(const int cgiFd)
{
  ConnectionData* connectionData = FindConnection(cgiFd);
  if (connectionData == nullptr)
  {
    return nullptr;
  }
  auto cgiIterator = connectionData->processes.find(cgiFd);
  if (cgiIterator == connectionData->processes.end())
  {
    return nullptr;
  }
  return &cgiIterator->second;
}

void ConnectionRegistry::EraseConnection(int connectionFd)
{
  auto it = connections_.find(connectionFd);
  if (it == connections_.end())
  {
    return;
  }

  ConnectionData& connectionData = it->second;
  FdToConnection_.erase(connectionData.timerData.timer_.GetFD());

  const auto& processes = connectionData.processes;
  for (const auto& process : processes)
  {
    FdToConnection_.erase(process.first);
  }
  connections_.erase(connectionFd);
}

void ConnectionRegistry::EraseCgiProcess(const int cgiFd)
{
  ConnectionData* connectionData = FindConnection(cgiFd);
  assert(connectionData != nullptr && "EraseCgiProcess: cgiFd is not registered");

  FdToConnection_.erase(cgiFd);
  connectionData->timerData.processTimestamps_.erase(cgiFd);
  connectionData->processes.erase(cgiFd);
}

std::size_t ConnectionRegistry::ConnectionCount(void)
{
  return connections_.size();
}
