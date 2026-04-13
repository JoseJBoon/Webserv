/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.hpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/13 18:26:09 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/13 18:26:12 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONNECTIONREGISTRY_H_
#define CONNECTIONREGISTRY_H_

#include <map>

#include "Connection.hpp"
#include "cgi/CGIProcess.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"

// Connection Registry responsible for storing the connections, processes and timers
// The primary key is the file descriptor
// connections is the main table
// processToConnection and timerToKey are two association (relation) tables, with the main goal to always link back
// to the Connection and/or CGIProcess
class ConnectionRegistry
{
  public:
    enum class KeyType
    {
      kConnection,
      kProcess
    };

    struct ConnectionPair
    {
        std::map<cgi::CGIProcess, TimerFD> processes;
        TimerFD timer;
    };

    struct TimerPair
    {
        int key;
        KeyType keyType;
    };

    struct ConnectionHash
    {
        std::size_t operator()(const Connection& connection) const noexcept
        {
          return std::hash<int>{}(connection.GetSocket().GetFD());
        }
    };

    Connection& GetConnection(int key);
    ConnectionPair& GetConnectionPair(const Connection& connection);
    cgi::CGIProcess& GetCGIProcess(int key);

    void CreateConnection(Socket&& socket);

    void RegisterCgiProcesses(const Connection& connection, std::vector<cgi::CGIProcess>&& processes);

  private:
    // IDEA: Single TimerData struct per connection that polls in short intervals (or nearest "timeout")
    // IDEA: have a single TimerFD that polls the cgi processes per Connection instead of TimerFD per cgi process
    struct TimerData
    {
        TimerFD timer_;
        std::vector<int> timestamps;  // 0 = Connection, >0 processes
        const int connectionTimeOut;
        const int processTimeOut;
    };

    std::unordered_map<Connection, ConnectionPair, ConnectionHash> connections_;
    std::map<int, int> processToConnection_;
    std::unordered_map<int, TimerPair> timerToKey_;
};
#endif  //  CONNECTIONREGISTRY_H_
