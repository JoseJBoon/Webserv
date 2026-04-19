/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.hpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/13 18:26:09 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/19 21:10:33 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONNECTIONREGISTRY_H_
#define CONNECTIONREGISTRY_H_

#include <chrono>
#include <optional>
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
        std::map<int, steady_point> processTimestamps_;  // deque; emplace_back would by default be sorted in asc order

        const int kProcessTimeOut = 10000;      // ms
        const int kConnectionTimeOut = 120000;  // ms
    };

    struct ConnectionData
    {
        Connection connection;
        std::map<int, cgi::CGIProcess, std::less<>> processes;
        TimerData timerData;
    };

    using iterator = std::unordered_map<int, ConnectionData>::iterator;
    using cgiIterator = std::map<int, cgi::CGIProcess>::iterator;

    Expected<iterator, bool> CreateConnection(Socket&& socket);
    std::optional<iterator> FindConnection(int Fd);
    std::optional<iterator> FindConnection(cgiIterator processIterator);
    void EmplaceCGIProcess(iterator it, cgi::CGIProcess&& process);
    std::optional<cgiIterator> FindCGIProcess(int cgiFd);

    void EraseConnection(int connectionFd);
    void EraseConnection(iterator connectionIterator);
    void EraseCgiProcess(cgiIterator processIterator);

    std::size_t ConnectionCount(void);

  private:
    std::unordered_map<int, ConnectionData> connections_;
    std::unordered_map<int, int> FdToConnection_;
};

#endif  //  CONNECTIONREGISTRY_H_
