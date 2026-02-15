/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIProcess.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/20 15:28:01 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/13 22:36:13 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CGIProcess.hpp"

#include <sys/socket.h>
#include <unistd.h>

#include <exception>
#include <utility>

#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIRequest.hpp"
#include "io/SharedFD.hpp"
#include "io/Socket.hpp"

namespace cgi
{
  std::pair<SharedFD, SharedFD> CGIProcess::RedirectStandardIO(const Socket& socket)
  {
    try
    {
      return {SharedFD::Dup2(socket, STDIN_FILENO), SharedFD::Dup2(socket, STDOUT_FILENO)};
    }
    catch (const std::exception& ex)
    {
      Logger::Log(LogLevel::ERROR, "Failed to redirect {} to stdin and stdout", socket);
    }
    return {};
  }

  Expected<CGIProcess, CGIErrorCode> CGIProcess::Fork(CGIRequest&& request) noexcept
  {
    Socket parent_socket, child_socket;
    try
    {
      std::tie(parent_socket, child_socket) = Socket::SocketPair(AF_UNIX, SOCK_STREAM, 0);
    }
    catch (const std::exception& ex)
    {
      return CGIErrorCode::kSocketPairError;
    }

    CGIProcess process{fork(), std::move(request)};
    if (process.IsError())
      return CGIErrorCode::kForkError;

    if (process.IsParent())
      process.socket_ = std::move(parent_socket);
    else
      process.socket_ = std::move(child_socket);
    return process;
  }

  /* ================================ PUBLIC ========================================== */

  bool CGIProcess::IsParent(void) const noexcept
  {
    return child_pid_ != 0;
  }

  bool CGIProcess::IsError(void) const noexcept
  {
    return child_pid_ == -1;
  }

  bool CGIProcess::IsCompleted(void) const noexcept
  {
    return state_ == CGIProcess::CGIState::kComplete;
  }

  void CGIProcess::CloseSocket(void) noexcept
  {
    socket_.Reset();
  }

  void CGIProcess::Update(void) noexcept
  {
    switch (state_)
    {
      case CGIState::kSendRequest:
        SendRequest();
        break;
      case CGIState::kAwaitResponse:
        AwaitResponse();
        break;
      case CGIState::kWaitPid:
        break;
      default:
        break;  // <- Error
    }
  }

  const Socket& CGIProcess::GetSocket(void) const noexcept
  {
    return socket_;
  }

  const CGIRequest& CGIProcess::GetRequest(void) const noexcept
  {
    return request_;
  }

  /* ================================ PRIVATE ========================================= */

  CGIProcess::CGIProcess(pid_t child_pid, const CGIRequest& request) : child_pid_(child_pid), request_(request) {}

  void CGIProcess::SendRequest(void) noexcept
  {
    std::size_t& leftover = request_.GetLeftover();
    ssize_t bytes = socket_.Send(request_.GetBody(), leftover, MSG_DONTWAIT);

    if (bytes < 1)
      state_ = CGIState::kError;
    else if (leftover == 0)
      state_ = CGIState::kAwaitResponse;
  }

  void CGIProcess::AwaitResponse(void) noexcept
  {
    ssize_t bytes = socket_.Recv(raw_response_, MSG_DONTWAIT);
    if (bytes == -1)
    {
      state_ = CGIState::kError;
      return;
    }
    if (bytes > 0)
      return;

    response_ = CGIResponse{raw_response_};
    if (response_.IsValid())
      state_ = CGIState::kWaitPid;
    else
      state_ = CGIState::kError;
  }
}  // namespace cgi
