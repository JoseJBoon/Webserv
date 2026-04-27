/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.cpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/14 14:53:43 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/27 10:09:45 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "ConnectionRegistry.hpp"

#include <cassert>

#include "Logger.hpp"
#include "cgi/CGIProcess.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"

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
  FdToConnection_.emplace(timerFd, connectionFd);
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
  Logger::Log(LogLevel::LDEBUG, "Erasing {} connection", connectionFd);
  connections_.erase(connectionFd);
}

void ConnectionRegistry::EraseCgiProcess(const int cgiFd)
{
  Logger::Log(LogLevel::LDEBUG, "Erasing {} cgi process", cgiFd);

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
