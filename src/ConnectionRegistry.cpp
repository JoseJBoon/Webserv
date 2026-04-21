/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.cpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/14 14:53:43 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/19 21:10:09 by jboon         ########   odam.nl         */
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

  auto timer = TimerFD::CreateMonotonicClock(0, interval);
  if (!timer.HasValue())
  {
    // TODO: PRINT ERROR
    Logger::Log(LogLevel::ERROR, "Failed to create TimerFd for connection");
    return nullptr;
  }
  const int timerFd = timer->GetFD();
  auto [it, inserted] = connections_.emplace(
      connectionFd,
      ConnectionData{Connection{std::move(socket)}, {}, TimerData{timer.ExtractValue(), steady_clock::now(), {}}});
  if (!inserted)
  {
    // TODO: LOG ERROR
    Logger::Log(LogLevel::ERROR, "Failed to insert connection");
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

// TODO: Add check for the emplace?
void ConnectionRegistry::EmplaceCGIProcess(ConnectionData& connectionData, cgi::CGIProcess&& process)
{
  const int connectionFd = connectionData.connection.GetSocket().GetFD();
  const int cgiFd = process.GetSocket().GetFD();

  Logger::Log(LogLevel::LDEBUG, "Emplacing {} CGI process into {}", cgiFd, connectionFd);
  auto& processes = connectionData.processes;
  TimerData& timerData = connectionData.timerData;

  timerData.processTimestamps_.emplace(cgiFd, steady_clock::now());
  FdToConnection_.emplace(cgiFd, connectionFd);
  auto it = processes.emplace(cgiFd, std::move(process));
  if (!it.second)
  {
    Logger::Log(LogLevel::LDEBUG, "Failed to emplace {} cgi process", cgiFd);
  }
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

  connectionData->timerData.processTimestamps_.erase(cgiFd);
  connectionData->processes.erase(cgiFd);
}

std::size_t ConnectionRegistry::ConnectionCount(void)
{
  return connections_.size();
}
