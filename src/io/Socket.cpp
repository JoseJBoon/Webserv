/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Socket.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/11 15:17:37 by jboon         #+#    #+#                 */
/*   Updated: 2025/12/11 15:17:38 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "io/Socket.hpp"

#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>

#include <algorithm>
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <cstring>
#include <ostream>
#include <string>
#include <string_view>

#include "Logger.hpp"
#include "exception/FileDescriptorException.hpp"
#include "io/SharedFD.hpp"

/* ======================================================== */
static std::string GetNameInfo2(struct sockaddr* addr, socklen_t addrlen)
{
  std::string str;
  char host[NI_MAXHOST];
  char serv[NI_MAXSERV];

  int status = getnameinfo(addr, addrlen, host, NI_MAXHOST, serv, NI_MAXSERV, NI_NUMERICHOST | NI_NUMERICSERV);
  if (status != 0)
  {
    Logger::Log(LogLevel::WARNING, "Failed to execute getnameinfo: {}", gai_strerror(status));
    return (std::string("UNKNOWN NAMEINFO"));
  }
  str.reserve(NI_MAXSERV + NI_MAXHOST + 1);
  str += host;
  str += ":";
  str += serv;
  return (str);
}

static std::string GetSocketInfo2(int sfd)
{
  struct sockaddr_storage addr_storage;
  socklen_t addrlen = sizeof(addr_storage);

  if (getsockname(sfd, (struct sockaddr*)&addr_storage, &addrlen) == -1)
  {
    Logger::Log(LogLevel::WARNING, "Failed to execute getsockname on fd {}: {}", sfd, strerror(errno));
    return std::string("UNKNOWN SOCKNAME");
  }
  return (GetNameInfo2((struct sockaddr*)&addr_storage, addrlen));
}
/* ======================================================== */

Socket Socket::CreateSocket(int domain, int type, int protocol)
{
  int socket_fd = socket(domain, type, protocol);
  if (socket_fd == -1)
    throw FileDescriptorException("CreateSocket", errno);

  return (Socket(socket_fd));
}

/**
 * @brief Create an IPv6 TCP socket for the specificed service (port)
 */
Socket Socket::CreateSocket(std::string_view service)
{
  addrinfo_t hints{};

  hints.ai_family = AF_INET6;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;

  Logger::Log(LogLevel::LDEBUG, "CreateSocket with [{}]", service.data());

  addrinfo_t* addr_info = GetAddrInfo(hints, nullptr, service.data());
  for (const addrinfo_t* curr = addr_info; curr != nullptr; curr = curr->ai_next)
  {
    int socket_fd = socket(curr->ai_family, curr->ai_socktype, curr->ai_protocol);
    if (socket_fd != -1)
    {
      Logger::Log(LogLevel::LDEBUG, "Possible socket {}", GetSocketInfo2(socket_fd));
      return (freeaddrinfo(addr_info), Socket(socket_fd));
    }
  }

  freeaddrinfo(addr_info);
  throw FileDescriptorException("CreateSocket", errno);
}

std::pair<Socket, Socket> Socket::SocketPair(int domain, int type, int protocol)
{
  int sv[2];
  if (socketpair(domain, type, protocol, sv) == -1)
    throw FileDescriptorException("socketpair", errno);
  return (std::make_pair<Socket, Socket>(Socket(sv[0]), Socket(sv[1])));
}

Socket::addrinfo_t* Socket::GetAddrInfo(addrinfo_t& hints, const char* host, const char* service)
{
  addrinfo_t* result;

  int status = getaddrinfo(host, service, &hints, &result);
  if (status != 0)
    throw FileDescriptorException("GetAddrInfo", gai_strerror(status));
  return (result);
}

void Socket::Bind(void)
{
  SocketAddress address;
  GetSockName(address);

  if (bind(fd_, address.GetAddrPointer(), address.addrlen) == -1)
    throw FileDescriptorException("Bind", errno);
}

void Socket::Listen(int backlog)
{
  if (listen(fd_, backlog) == -1)
    throw FileDescriptorException("Listen", errno);
}

Socket Socket::Accept4(int flags)
{
  SocketAddress address;

  int client_fd = accept4(fd_, address.GetAddrPointer(), address.GetAddrlenPointer(), flags);
  if (client_fd == -1 && !is_non_blocking_)
    throw FileDescriptorException("Accept4", errno);
  return (Socket(client_fd, ((flags & SOCK_NONBLOCK) == SOCK_NONBLOCK)));
}

void Socket::Connect(std::string_view host, std::string_view port)
{
  addrinfo_t hints{}, *result;

  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  result = GetAddrInfo(hints, host.data(), port.data());

  if (connect(fd_, result->ai_addr, result->ai_addrlen) == -1)
    throw FileDescriptorException("Connect", errno);
}

void Socket::SetSockOpt(int level, int optname, const void* optval, socklen_t optlen)
{
  if (setsockopt(fd_, level, optname, optval, sizeof(optlen)) == -1)
    throw FileDescriptorException("SetSockOpt", errno);
}

void Socket::SetNonBlocking(bool is_non_blocking)
{
  int flags = Fcntl(F_GETFL);
  if (is_non_blocking)
    flags = (flags | O_NONBLOCK);
  else
    flags = (flags | (~O_NONBLOCK));

  Fcntl(F_SETFL, flags);
  is_non_blocking_ = is_non_blocking;
}

/**
 * @brief Wrapper around the recv system call. Will continously attempt to read until the max chunk size has reached or
 * bytes read is less than 1. Any successful read to the buffer will append it to the msg string.
 * @return total amount of bytes received
 *
 * If bytes is zero that means the client closed the connection
 *
 * If bytes is equal to -1 that means, if non blocking is set, that the end of the buffer has been reaced (EAGAIN,
 * EWOULDBLOCK) or an error occured.
 */
ssize_t Socket::Recv(std::string& msg, int flags, std::size_t max_chunk_size)
{
  constexpr std::size_t buf_size = 1024;
  assert(max_chunk_size >= buf_size && "buf_size is greater than maximum chunk size");

  char buf[buf_size];
  std::size_t total{};
  while (total < max_chunk_size)
  {
    ssize_t bytes = recv(fd_, buf, buf_size, flags);
    if (bytes < 1)
      return (bytes);
    msg.append(buf, static_cast<std::size_t>(bytes));
    total += static_cast<std::size_t>(bytes);
  }
  return (static_cast<ssize_t>(total));
}

/**
 * @brief Wrapper around the send system call. Will continously attempt to send until the max chunk size has reached
 * or bytes sent is less than 1. Any successful send to the buffer will substract the amount of bytes from leftover.
 * @return total amount of bytes sent
 *
 * If bytes is zero that means the client closed the connection
 *
 * If bytes is equal to -1 that means, if non blocking is set, that the end of the buffer has been reaced (EAGAIN,
 * EWOULDBLOCK) or an error occured.
 */
ssize_t Socket::Send(const std::string& msg, std::size_t& leftover, int flags, std::size_t max_chunk_size)
{
  const char* buf = msg.data() + (msg.size() - leftover);

  std::size_t bytes_sent{};
  while (bytes_sent < max_chunk_size && leftover > 0)
  {
    ssize_t bytes = send(fd_, buf, std::min(leftover, max_chunk_size), flags);
    if (bytes < 1)
      return (bytes);
    bytes_sent += static_cast<std::size_t>(bytes);
    leftover -= static_cast<std::size_t>(bytes);
    buf += static_cast<std::size_t>(bytes);
  }
  return (bytes_sent);
}

std::string_view Socket::GetSocketInfo(void) const
{
  return (socket_info_);
}

std::ostream& operator<<(std::ostream& os, const Socket& socket)
{
  return (os << socket.fd_ << ", " << socket.socket_info_);
}

/* +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ PRIVATE +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ */

Socket::Socket(int socket_fd, bool is_non_blocking) : SharedFD(socket_fd), is_non_blocking_(is_non_blocking)
{
  socket_info_ = GetSocketInfo2(fd_);
  Logger::Log(LogLevel::LDEBUG, "Socket {}", socket_info_);
}

std::string Socket::GetNameInfo(void) const
{
  SocketAddress address;
  std::string str;
  char host[NI_MAXHOST];
  char serv[NI_MAXSERV];

  GetSockName(address);
  int status = getnameinfo(address.GetAddrPointer(), address.addrlen, host, NI_MAXHOST, serv, NI_MAXSERV,
                           NI_NUMERICHOST | NI_NUMERICSERV);
  if (status != 0)
    throw FileDescriptorException("GetNameInfo", gai_strerror(status));

  str.reserve(NI_MAXSERV + NI_MAXHOST + 1);
  str += host;
  str += ":";
  str += serv;

  Logger::Log(LogLevel::LDEBUG, "GetNameInfo: {} {} ({} {})", fd_, str, host, serv);
  return (str);
}

void Socket::GetSockName(SocketAddress& address) const
{
  if (getsockname(fd_, address.GetAddrPointer(), address.GetAddrlenPointer()) == -1)
    throw FileDescriptorException("GetSocketInfo", errno);
}
