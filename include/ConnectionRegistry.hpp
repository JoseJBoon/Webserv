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

#include <algorithm>
#include <chrono>
#include <set>
#include <unordered_map>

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
    using steady_clock = std::chrono::steady_clock;
    using steady_point = std::chrono::time_point<steady_clock>;

  public:
    enum class KeyType
    {
      kConnection,
      kProcess
    };

    struct TimerData
    {
        TimerFD timer_;
        steady_point connectionTimestamp_;
        std::map<int, steady_point> processTimestamps_;

        const int kProcessTimeOut = 10;
        const int kConnectionTimeOut = 120;
    };

    struct ConnectionPair
    {
        std::set<cgi::CGIProcess> processes;
        TimerData timerData;
    };

    struct TimerPair
    {
        int key;
        KeyType keyType;
    };

    struct ConnectionHash
    {
        using is_transparent = void;  // heterogeneous loopup :smile:

        std::size_t operator()(const Connection& connection) const noexcept
        {
          return std::hash<int>{}(connection.GetSocket().GetFD());
        }

        std::size_t operator()(int fd) const noexcept
        {
          return std::hash<int>{}(fd);
        }
    };

    struct ConnectionEqual
    {
        using is_transparent = void;  // heterogeneous loopup :smile:

        bool operator()(const Connection& lhs, const Connection& rhs) const noexcept
        {
          return lhs.GetSocket().GetFD() == rhs.GetSocket().GetFD();
        }

        bool operator()(const Connection& connection, int fd) const noexcept
        {
          return connection.GetSocket().GetFD() == fd;
        }

        bool operator()(int fd, const Connection& connection) const noexcept
        {
          return fd == connection.GetSocket().GetFD();
        }
    };

    using ConnectionIterator =
        std::unordered_map<Connection, ConnectionPair, ConnectionHash, ConnectionEqual>::iterator;

    bool CreateConnection(Socket&& socket);
    void EraseConnection(int connectionFd);
    bool RegisterCgiProcesses(const Connection& connection, std::vector<cgi::CGIProcess>&& processes);
    ConnectionIterator& GetConnection(int connectionFd);
    cgi::CGIProcess& GetCGIProcess(int cgiFd);

  private:
    std::unordered_map<Connection, ConnectionPair, ConnectionHash> connections_;
    std::unordered_map<int, int> processToConnection_;
    std::unordered_map<int, TimerPair> timerToKey_;
};

#endif  //  CONNECTIONREGISTRY_H_
