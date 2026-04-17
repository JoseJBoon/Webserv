/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.cpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/14 14:53:43 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/14 14:53:45 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "ConnectionRegistry.hpp"

#include <cassert>
#include <optional>

#include "Expected.hpp"
#include "cgi/CGIProcess.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"

Expected<ConnectionRegistry::iterator, bool> ConnectionRegistry::CreateConnection(Socket&& socket)
{
  const int interval = 1;

  auto timer = TimerFD::CreateMonotonicClock(0, interval);
  if (!timer.HasValue())
  {
    // TODO: PRINT ERROR
    return false;
  }
  auto [it, inserted] = connections_.emplace(
      socket.GetFD(),
      ConnectionData{Connection{std::move(socket)}, {}, TimerData{timer.ExtractValue(), steady_clock::now(), {}}});
  if (!inserted)
  {
    // TODO: LOG ERROR
    connections_.erase(it);
    return false;
  }
  FdToConnection_.emplace(timer->GetFD(), socket.GetFD());
  return std::move(it);
}

std::optional<ConnectionRegistry::iterator> ConnectionRegistry::FindConnection(int connectionFd)
{
  auto connectionIterator = connections_.find(connectionFd);
  if (connectionIterator == connections_.end())
  {
    return std::nullopt;
  }
  return connectionIterator;
}

std::optional<ConnectionRegistry::iterator> ConnectionRegistry::FindConnection(
    ConnectionRegistry::cgiIterator processIterator)
{
  auto it = FdToConnection_.find(processIterator->first);
  assert(it != FdToConnection_.end() && "cgiFD not found in FdToConnection");

  auto connectionIterator = connections_.find(it->second);
  if (connectionIterator == connections_.end())
  {
    return std::nullopt;
  }
  return connectionIterator;
}

void ConnectionRegistry::EmplaceCGIProcess(ConnectionRegistry::iterator it, cgi::CGIProcess&& process)
{
  const int fd = process.GetSocket().GetFD();
  auto& processes = it->second.processes;
  TimerData& timerData = it->second.timerData;

  timerData.processTimestamps_.emplace(fd, steady_clock::now());
  FdToConnection_.emplace(fd, it->second.connection.GetSocket().GetFD());
  processes.emplace(fd, std::move(process));
}

// TODO: optional? return pair<connection, process>?
ConnectionRegistry::cgiIterator ConnectionRegistry::FindCGIProcess(const int cgiFd)
{
  auto it = FdToConnection_.find(cgiFd);
  assert(it != FdToConnection_.end() && "cgiFD not found in FdToConnection");

  auto connectionIterator = connections_.find(it->second);
  assert(connectionIterator != connections_.end() && "connectionFd not found in connections_");

  auto& processes = connectionIterator->second.processes;
  auto cgiIterator = processes.find(cgiFd);
  assert(cgiIterator != processes.end() && "cgiIterator not found in processes");

  return cgiIterator;
}

void ConnectionRegistry::EraseConnection(int fd)
{
  connections_.erase(fd);
}

void ConnectionRegistry::EraseConnection(ConnectionRegistry::iterator connectionIterator)
{
  connections_.erase(connectionIterator);
}

void ConnectionRegistry::EraseCgiProcess(ConnectionRegistry::cgiIterator processIterator)
{
  auto it = FdToConnection_.find(processIterator->first);
  assert(it != FdToConnection_.end() && "cgiFD not found in FdToConnection");

  auto connectionIterator = connections_.find(it->second);
  assert(connectionIterator != connections_.end() && "connectionFd not found in connections_");

  connectionIterator->second.timerData.processTimestamps_.erase(processIterator->first);
  connectionIterator->second.processes.erase(processIterator);
}

std::size_t ConnectionRegistry::ConnectionCount(void)
{
  return connections_.size();
}
