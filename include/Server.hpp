/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 14:04:06 by bewong        #+#    #+#                 */
/*   Updated: 2026/03/17 14:34:13 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_H_
#define SERVER_H_

#include <netdb.h>

#include <string>

#include "Connection.hpp"
#include "EpollManager.hpp"
#include "config/ServerRegistry.hpp"
#include "http/SessionManager.hpp"
#include "io/Socket.hpp"

// TODO: replace with actual Router
class Router
{
};

class Server
{
    using ipport = std::pair<std::string, std::string>;  // TODO: Remove later

  public:
    Server(void) = delete;
    Server(const ipport& ipport, Socket::Type type, const ServerRegistry& serverRegistry);
    Server(const std::string& service, const ServerRegistry& serverRegistry);
    ~Server(void);
    Server(const Server& other) = delete;
    Server(Server&& other) noexcept = default;
    Server& operator=(const Server& rhs) = delete;
    Server& operator=(Server&& rhs) noexcept = delete;

    void ListenAndRegister(EpollManager& manager, int max_connections = SOMAXCONN);

  private:
    using addrinfo_t = struct addrinfo;
    using sockaddr_storage_t = struct sockaddr_storage;
    using ConnectionIterator = std::unordered_map<int, Connection>::iterator;

    void Accept(EpollManager& manager, const struct epoll_event& event);
    void HandleConnection(EpollManager& mananger, const struct epoll_event& event);
    void CloseConnection(EpollManager& manager, ConnectionIterator connection);

    ipport ipport_;
    Socket socket_;
    const ServerRegistry& serverRegistry_;
    Router router_;
    SessionManager sessionManager_;
    std::unordered_map<int, Connection> connections_;
};

#endif  // SERVER_H_
