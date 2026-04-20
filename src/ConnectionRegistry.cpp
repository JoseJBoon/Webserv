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
#include <optional>

#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGIProcess.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"

Expected<ConnectionRegistry::iterator, bool> ConnectionRegistry::CreateConnection(Socket&& socket)
{
  const int interval = 1;
  const int connectionFd = socket.GetFD();

  auto timer = TimerFD::CreateMonotonicClock(0, interval);
  if (!timer.HasValue())
  {
    // TODO: PRINT ERROR
    Logger::Log(LogLevel::ERROR, "Failed to create TimerFd for connection");
    return false;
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
    return false;
  }
  FdToConnection_.emplace(timerFd, connectionFd);
  return std::move(it);
}

std::optional<ConnectionRegistry::iterator> ConnectionRegistry::FindConnection(int Fd)
{
  auto connectionIterator = connections_.find(Fd);
  if (connectionIterator != connections_.end())
  {
    return connectionIterator;
  }
  auto iterator = FdToConnection_.find(Fd);
  if (iterator == FdToConnection_.end())
  {
    return std::nullopt;
  }
  connectionIterator = connections_.find(iterator->second);
  if (connectionIterator == connections_.end())
  {
    return std::nullopt;
  }
  return connectionIterator;
}

void ConnectionRegistry::EmplaceCGIProcess(ConnectionRegistry::iterator it, cgi::CGIProcess&& process)
{
  Logger::Log(LogLevel::LDEBUG, "Emplacing {} CGI process into {}", process.GetSocket().GetFD(), it->first);
  const int cgiFd = process.GetSocket().GetFD();
  auto& processes = it->second.processes;
  TimerData& timerData = it->second.timerData;

  timerData.processTimestamps_.emplace(cgiFd, steady_clock::now());
  FdToConnection_.emplace(cgiFd, it->first);
  auto it2 = processes.emplace(cgiFd, std::move(process));
  Logger::Log(LogLevel::LDEBUG, "{} => {}", it2.first->first, it2.second);
}

std::optional<ConnectionRegistry::cgiIterator> ConnectionRegistry::FindCGIProcess(const int cgiFd)
{
  auto it = FdToConnection_.find(cgiFd);
  assert(it != FdToConnection_.end() && "cgiFD not found in FdToConnection");

  auto connectionIterator = connections_.find(it->second);
  assert(connectionIterator != connections_.end() && "connectionFd not found in connections_");

  auto& processes = connectionIterator->second.processes;
  auto cgiIterator = processes.find(cgiFd);
  assert(cgiIterator != processes.end() && "cgiIterator not found in processes");
  Logger::Log(LogLevel::LDEBUG, "Found: {}", cgiIterator->first);

  return cgiIterator;
}

void ConnectionRegistry::EraseConnection(int connectionFd)
{
  connections_.erase(connectionFd);
}

void ConnectionRegistry::EraseCgiProcess(const int cgiFd)
{
  // TODO: Use FindConnection instead... use assert on the optional
  auto it = FdToConnection_.find(cgiFd);
  assert(it != FdToConnection_.end() && "cgiFD not found in FdToConnection");

  auto connectionIterator = connections_.find(it->second);
  assert(connectionIterator != connections_.end() && "connectionFd not found in connections_");

  connectionIterator->second.timerData.processTimestamps_.erase(cgiFd);
  connectionIterator->second.processes.erase(cgiFd);
}

std::size_t ConnectionRegistry::ConnectionCount(void)
{
  return connections_.size();
}
