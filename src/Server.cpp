/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Server.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/18 12:43:53 by jboon         #+#    #+#                 */
/*   Updated: 2025/12/18 14:34:41 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Server.hpp"

#include <sys/epoll.h>

#include <cassert>
#include <cerrno>
#include <cstring>
#include <string>

#include "Logger.hpp"
#include "io/Socket.hpp"

Server::Server(std::string_view service)
{
  socket_ = Socket::CreateSocket(service);

  fcntl(socket_.GetFD(), F_SETFL, O_NONBLOCK);

  // socket_.SetNonBlocking(true);
  const int yes{1};
  socket_.SetSockOpt(SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
  // By default dual stack socket is enabled on linux systems, but on other systems you might need to enable it
  // const int no{0};
  // socket_.SetSockOpt(IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
  socket_.Bind();

  Logger::Log(LogLevel::INFO, "Server succesfully created and is bound to the socket <{}>", socket_);
}

Server::~Server(void)
{
  Logger::Log(LogLevel::INFO, "Server <{}> shutting down with {} active connections", socket_, connections_.size());
}

void Server::ListenAndRegister(EpollManager& manager, int max_connections)
{
  socket_.Listen(max_connections);
  manager.AddFd(static_cast<int>(socket_), EPOLLIN | EPOLLERR,
                [this](EpollManager& manager, const struct epoll_event& event)
                {
                  this->Accept(manager, event);
                });
  Logger::Log(LogLevel::INFO, "Server is now listening on socket <{}>", socket_);
}

void Server::Accept(EpollManager& manager, const struct epoll_event&)
{
  const int max_accept = 100;
  auto callback = [this](EpollManager& manager, const struct epoll_event& event)
  {
    this->HandleRequest(manager, event);
  };

  for (int i = 0; i < max_accept; ++i)
  {
    Logger::Log(LogLevel::LDEBUG, "Server {} ACCEPT", socket_);
    Socket client = socket_.Accept4(SOCK_NONBLOCK);
    if (client.GetFD() == -1)
      break;

    Logger::Log(LogLevel::LDEBUG, "Server {} adding {} ({})", socket_, client, connections_.size());
    auto [it, status] = connections_.emplace(client.GetFD(), Connection{client});
    if (status)
    {
      Logger::Log(LogLevel::CRITICAL,
                  "Server <{}> tried to emplace for <{}> but an entry was already there and will now reset the "
                  "Connection state",
                  socket_, client);
      it->second.Clear();
      it->second.socket = std::move(client);
    }

    if (manager.TryAddFd(static_cast<int>(client), EPOLLIN, callback))
    {
      Logger::Log(LogLevel::INFO, "Server <{}> accepted client connection <{}>", socket_, client);
    }
    else
    {
      Logger::Log(LogLevel::ERROR,
                  "Server <{}> unable to register the client <{}> into the poll. Dropping the connection!", socket_,
                  client);
      // TODO: Send HTTP response directly before closing the connection
      CloseConnection(manager, it);
    }
  }
}

void Server::CloseConnection(EpollManager& manager, ConnectionIterator it)
{
  Logger::Log(LogLevel::INFO, "Server <{}> closing <{}> connection", socket_, it->first);
  manager.RemoveFd(it->first);
  connections_.erase(it);
}

void Server::HandleRequest(EpollManager& manager, const struct epoll_event& event)
{
  ConnectionIterator it = connections_.find(event.data.fd);
  if ((event.events & (EPOLLERR | EPOLLHUP)) != 0)
    return (CloseConnection(manager, it));

  auto& [client_fd, connection] = *it;
  std::string msg;  // TODO: retrieve from HTTP Message Request
  if (connection.socket.Recv(msg))
  {
    Logger::Log(LogLevel::INFO, "Server <{}> connection with <{}> got closed by client", socket_, client_fd);
    return (CloseConnection(manager, it));
  }

  if (msg.size() == 0 || msg.find('\n') == std::string::npos)
    return;

  // try parse and update parser state
  //  find empty newline to handle the header/meta data part

  // TODO: Log received request message from client

  // parse of the data complete goto next state
  auto callback = [this](EpollManager& manager, const struct epoll_event& event)
  {
    this->HandleResponse(manager, event);
  };
  manager.ModifyFd(client_fd, EPOLLOUT, callback);
}

void Server::HandleResponse(EpollManager& manager, const struct epoll_event& event)
{
  ConnectionIterator it = connections_.find(event.data.fd);
  if ((event.events & (EPOLLERR | EPOLLHUP)) != 0)
    return (CloseConnection(manager, it));

  auto& [client_fd, connection] = *it;
  std::string msg{"Hello from Server\r\n"};
  std::size_t tmp{msg.size()};  // TODO: retrieve from HTTP Message Response

  // construct the http reponse

  if (!connection.socket.Send(msg, tmp))
    return (CloseConnection(manager, it));

  // TODO: Log received response message to client (without the body)

  auto callback = [this](EpollManager& manager, const struct epoll_event& event)
  {
    this->HandleRequest(manager, event);
  };
  manager.ModifyFd(client_fd, EPOLLIN, callback);  // client must close the connection or timeout
}

void Server::Connection::Clear(void)
{
  request.reset();
  response.reset();
  socket.Reset();
  bytes_remaining = 0;
}
