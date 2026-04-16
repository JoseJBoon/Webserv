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

#include <chrono>
#include <optional>
#include <set>
#include <unordered_map>

#include "Connection.hpp"
#include "Expected.hpp"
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
    struct TimerData
    {
        TimerFD timer_;
        steady_point connectionTimestamp_;
        std::map<int, steady_point> processTimestamps_;

        const int kProcessTimeOut = 10;
        const int kConnectionTimeOut = 120;
    };

    struct ConnectionData
    {
        Connection connection;
        std::set<cgi::CGIProcess> processes;
        TimerData timerData;
    };

    using iterator = std::unordered_map<int, ConnectionData>::iterator;

    Expected<iterator, bool> CreateConnection(Socket&& socket);
    std::optional<iterator> FindConnection(int connectionFd);
    void EmplaceCGIProcess(iterator it, cgi::CGIProcess&& process);

    void EraseConnection(int connectionFd);
    void EraseConnection(iterator connectionIterator);
    cgi::CGIProcess& GetCGIProcess(int cgiFd);

  private:
    std::unordered_map<int, ConnectionData> connections_;
    std::unordered_map<int, int> FdToConnection_;
};

#endif  //  CONNECTIONREGISTRY_H_
