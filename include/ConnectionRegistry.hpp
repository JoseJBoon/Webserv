/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ConnectionRegistry.hpp                             :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/04/13 18:26:09 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/27 18:47:42 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONNECTIONREGISTRY_H_
#define CONNECTIONREGISTRY_H_

#include <chrono>
#include <unordered_map>

#include "Connection.hpp"
#include "cgi/CGIProcess.hpp"
#include "io/Socket.hpp"
#include "io/TimerFD.hpp"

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

        const int kProcessTimeOut = 10000;      // ms
        const int kConnectionTimeOut = 120000;  // ms
    };

    struct ConnectionData
    {
        Connection connection;
        std::map<int, cgi::CGIProcess, std::less<>> processes;
        TimerData timerData;
    };

    ConnectionRegistry(void);

    ConnectionData* CreateConnection(Socket&& socket);
    bool EmplaceCGIProcess(ConnectionData& connectionData, cgi::CGIProcess&& process);
    ConnectionData* FindConnection(int Fd);
    cgi::CGIProcess* FindCGIProcess(int cgiFd);
    void EraseConnection(int connectionFd);
    void EraseCgiProcess(int cgiFd);
    std::size_t ConnectionCount(void);

  private:
    std::unordered_map<int, ConnectionData> connections_;
    std::unordered_map<int, int> FdToConnection_;
};

#endif  //  CONNECTIONREGISTRY_H_
