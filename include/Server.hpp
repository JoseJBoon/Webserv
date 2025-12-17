/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/18 12:41:29 by jboon         #+#    #+#                 */
/*   Updated: 2025/12/17 18:21:58 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_H_
#define SERVER_H_

#include <netdb.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <optional>

#include "EpollManager.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPParser.hpp"
struct Connection;


class Server
{
  public:
    Server(std::string_view service);
    ~Server(void);
    Server(void) = delete;
    Server(const Server& other) = delete;
    Server(Server&& other) noexcept = delete;
    Server& operator=(const Server& rhs) = delete;
    Server& operator=(Server&& rhs) noexcept = delete;

    void ListenAndRegister(EpollManager& manager, int max_connections = SOMAXCONN);
    bool Recv(int fd, std::string& msg, std::size_t max_chunk_size = 1024);
    bool Send(int fd, const std::string& msg, std::size_t& leftover, std::size_t max_chunk_size = 4096);

  private:
    struct Connection
    {
        HTTPParser parser;
        std::optional<HTTPRequest> request;
        std::optional<HTTPResponse> response;
        std::string client_info;
        std::size_t bytes_remaining = 0;  // Without this member the Connection size is equal to 64 bytes
        std::string send_buffer;      // serialized HTTP response

        void Clear(void);
    };  // Current size 72 bytes

    using addrinfo_t = struct addrinfo;
    using sockaddr_storage_t = struct sockaddr_storage;
    using ConnectionIterator = std::unordered_map<int, Connection>::iterator;

    addrinfo_t* GetAddrinfo(std::string_view service);
    int SocketAndBind(const addrinfo_t* result);

    void Accept(EpollManager& manager, const struct epoll_event&);
    void HandleRequest(EpollManager& manager, const struct epoll_event&);
    void HandleResponse(EpollManager& manager, const struct epoll_event&);
    void CloseConnection(EpollManager& manager, ConnectionIterator it);
    void QueueResponse(EpollManager& manager, int client_fd, Connection& connection, HTTPResponse res);
    void ParseRequest(std::string_view data);


    int socket_fd_ = -1;
    std::string socket_info_;
    std::unordered_map<int, Connection> connections_;
};

#endif  // SERVER_H_
