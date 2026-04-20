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
    return false;
  }
  const int timerFd = timer->GetFD();
  auto [it, inserted] = connections_.emplace(
      connectionFd,
      ConnectionData{Connection{std::move(socket)}, {}, TimerData{timer.ExtractValue(), steady_clock::now(), {}}});
  if (!inserted)
  {
    // TODO: LOG ERROR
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

// TODO: Remove this!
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
  const int cgiFd = process.GetSocket().GetFD();
  auto& processes = it->second.processes;
  TimerData& timerData = it->second.timerData;

  timerData.processTimestamps_.emplace(cgiFd, steady_clock::now());
  FdToConnection_.emplace(cgiFd, it->second.connection.GetSocket().GetFD());
  processes.emplace(cgiFd, std::move(process));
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

  return cgiIterator;
}

// TODO: Remove this?
void ConnectionRegistry::EraseConnection(int connectionFd)
{
  connections_.erase(connectionFd);
}

void ConnectionRegistry::EraseConnection(ConnectionRegistry::iterator connectionIterator)
{
  connections_.erase(connectionIterator);
}

void ConnectionRegistry::EraseCgiProcess(ConnectionRegistry::cgiIterator processIterator)
{
  // TODO: Use FindConnection instead... use assert on the optional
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
