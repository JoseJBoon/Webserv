/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 12:41:29 by jboon             #+#    #+#             */
/*   Updated: 2026/01/07 17:27:09 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_H_
#define SERVER_H_

#include <netdb.h>

#include <memory>
#include <optional>
#include <unordered_map>

#include "EpollManager.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "io/Socket.hpp"

struct Connection;

class Server
{
  public:
    Server(const char* service);
    ~Server(void);
    Server(void) = delete;
    Server(const Server& other) = delete;
    Server(Server&& other) noexcept = delete;
    Server& operator=(const Server& rhs) = delete;
    Server& operator=(Server&& rhs) noexcept = delete;

    void ListenAndRegister(EpollManager& manager, int max_connections = SOMAXCONN);

  private:
    struct Connection
    {
        HTTPParser parser;
        std::optional<HTTPRequest> request;
        std::optional<HTTPResponse> response;
        std::string client_info;
        std::size_t bytes_remaining = 0;  // Without this member the Connection size is equal to 64 bytes
        std::string send_buffer;          // serialized HTTP response
        Connection(const Socket& s) : socket(s) {}

        void Clear(void);

        Socket socket;
    };  // Current size 72 bytes

    using addrinfo_t = struct addrinfo;
    using sockaddr_storage_t = struct sockaddr_storage;
    using ConnectionIterator = std::unordered_map<int, Connection>::iterator;

    void Accept(EpollManager& manager, const struct epoll_event&);
    void HandleRequest(EpollManager& manager, const struct epoll_event&);
    void HandleResponse(EpollManager& manager, const struct epoll_event&);
    void CloseConnection(EpollManager& manager, ConnectionIterator it);
    void QueueResponse(EpollManager& manager, int client_fd, Connection& connection, HTTPResponse res);
    void ParseRequest(std::string_view data);

    Socket socket_;
    std::unordered_map<int, Connection> connections_;
};

#endif  // SERVER_H_
