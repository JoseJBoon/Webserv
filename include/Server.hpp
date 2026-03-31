/* *4************************************************************************* */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 14:04:06 by bewong        #+#    #+#                 */
/*   Updated: 2026/03/31 10:30:14 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_H_
#define SERVER_H_

#include <netdb.h>

#include "Connection.hpp"
#include "EpollManager.hpp"
#include "config/ServerRegistry.hpp"
#include "http/SessionManager.hpp"
#include "io/Socket.hpp"
#include "router/Router.hpp"

class Server
{
  public:
    Server(const char* service, const ServerRegistry& registry);
    ~Server(void);
    Server(void) = delete;
    Server(const Server& other) = delete;
    Server(Server&& other) noexcept = delete;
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

    void EnableEvents(EpollManager& manager, int fd, bool wantWrite);
    void HandleHangupOnly(EpollManager& manager, const epoll_event& event);
    bool CheckEvents(EpollManager& manager, const epoll_event& event, ConnectionIterator& it);

    const ServerView* SelectServer(const HTTPRequest& req) const;
    HTTPResponse RouteRequest(const HTTPRequest& req) const;
	
    Socket socket_;
    const ServerRegistry& registry_;
    Router router_;
    SessionManager sessionManager_;
    std::unordered_map<int, Connection> connections_;
};
#endif  // SERVER_H_
