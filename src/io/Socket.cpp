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

#include <netdb.h>
#include <sys/socket.h>

#include <cerrno>
#include <cstring>
#include <ostream>
#include <string>
#include <string_view>

#include "exception/FileDescriptorException.hpp"

Socket Socket::CreateSocket(int domain, int type, int protocol)
{
  int socket_fd = socket(domain, type, protocol);
  if (socket_fd == -1)
    throw FileDescriptorException("CreateSocket", errno);

  return (Socket(socket_fd));
}

Socket Socket::CreateSocket(std::string_view service)
{
  addrinfo_t* addr_info = GetAddrInfo(service);
  for (const addrinfo_t* curr = addr_info; curr != nullptr; curr = curr->ai_next)
  {
    int socket_fd = socket(curr->ai_family, curr->ai_socktype, curr->ai_protocol);
    if (socket_fd != -1)
      return (freeaddrinfo(addr_info), Socket(socket_fd));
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

Socket::addrinfo_t* Socket::GetAddrInfo(std::string_view service)
{
  addrinfo_t hints;
  addrinfo_t* result;

  std::memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET6;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;

  int status = getaddrinfo(NULL, service.data(), &hints, &result);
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
  return (Socket(client_fd, (SOCK_NONBLOCK & flags != 0)));
}

int Socket::SetSockOpt(int)
{
  return (0);
}

std::string_view Socket::GetSocketInfo(void) const
{
  return (socket_info_);
}

// Recv and Send

std::ostream& operator<<(std::ostream& os, const Socket& socket)
{
  return (os << socket.socket_info_);
}

/* +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ PRIVATE +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+ */

Socket::Socket(int socket_fd) : SharedFD(socket_fd)
{
  socket_info_ = GetNameInfo();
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
  return (str);
}

void Socket::GetSockName(SocketAddress& address) const
{
  if (getsockname(fd_, address.GetAddrPointer(), address.GetAddrlenPointer()) == -1)
    throw FileDescriptorException("GetSocketInfo", errno);
}
