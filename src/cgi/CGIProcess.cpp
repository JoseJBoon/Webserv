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
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <utility>

#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIRequest.hpp"
#include "cgi/CGIResponse.hpp"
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
    {
      process.state_ = CGIState::kSendRequest;
      process.socket_ = std::move(parent_socket);
    }
    else
    {
      process.state_ = CGIState::kAwaitResponse;
      process.socket_ = std::move(child_socket);
    }
    return process;
  }

  /* ================================ PUBLIC ========================================== */

  CGIProcess::~CGIProcess(void)
  {
    if (child_pid_ > 0)
    {
      KillChild();
      WaitPid(true);  // TODO: log something?
    }
  }

  bool CGIProcess::IsParent(void) const noexcept
  {
    return child_pid_ != 0;
  }

  bool CGIProcess::IsError(void) const noexcept
  {
    return state_ == CGIState::kError;
  }

  bool CGIProcess::IsCompleted(void) const noexcept
  {
    return state_ == CGIProcess::CGIState::kComplete;
  }

  void CGIProcess::CloseSocket(void) noexcept
  {
    socket_.Reset();
  }

  CGIProcess::CGIState CGIProcess::Update(void) noexcept
  {
    switch (state_)
    {
      case CGIState::kSendRequest:
        state_ = SendRequest();
        break;
      case CGIState::kAwaitResponse:
        state_ = AwaitResponse();
        break;
      case CGIState::kWaitPid:
        state_ = WaitPid();
        break;
      default:
        break;
    }

    return state_;
  }

  CGIProcess::CGIState CGIProcess::WaitPid(bool wait_for_child) noexcept
  {
    if (child_pid_ == -1)
      return state_;

    errno = 0;
    int options = wait_for_child ? 0 : WNOHANG;
    pid_t waited_on = waitpid(child_pid_, &wait_status_, options);
    if (waited_on == child_pid_ || (waited_on == -1 && errno != EINTR))
    {
      // Store the
      child_pid_ = -1;
      return CGIState::kComplete;
    }
    return CGIState::kWaitPid;
  }

  bool CGIProcess::KillChild(void) noexcept
  {
    if (child_pid_ == -1)
      return false;
    return kill(child_pid_, SIGKILL) == 0;
  }

  const Socket& CGIProcess::GetSocket(void) const noexcept
  {
    return socket_;
  }

  const CGIRequest& CGIProcess::GetRequest(void) const noexcept
  {
    return request_;
  }

  const CGIResponse& CGIProcess::GetResponse(void) const noexcept
  {
    return response_;
  }

  int CGIProcess::GetWaitStatus(void) const noexcept
  {
    if (WIFEXITED(wait_status_))
      return WEXITSTATUS(wait_status_);
    if (WIFSIGNALED(wait_status_))
      return 128 + WTERMSIG(wait_status_);
    return wait_status_;
  }

  /* ================================ PRIVATE ========================================= */

  CGIProcess::CGIProcess(pid_t child_pid, const CGIRequest& request) : child_pid_(child_pid), request_(request) {}

  CGIProcess::CGIState CGIProcess::SendRequest(void) noexcept
  {
    std::size_t& leftover = request_.GetLeftover();
    ssize_t bytes = socket_.Send(request_.GetBody(), leftover, MSG_DONTWAIT);

    if (bytes < 1)
    {
// TODO: Everything relies working with epoll but with the integration test it does without it...
#ifdef UNIT_TEST
      if (errno == EWOULDBLOCK || errno == EAGAIN)
        return state_;
#endif
      return CGIState::kError;
    }
    else if (leftover == 0)
    {
      return CGIState::kAwaitResponse;
    }
    return state_;
  }

  CGIProcess::CGIState CGIProcess::AwaitResponse(void) noexcept
  {
    ssize_t bytes = socket_.Recv(raw_response_, MSG_DONTWAIT);
    if (bytes > 0)
      return state_;

    if (bytes == -1)
    {
#ifdef UNIT_TEST
      if (errno == EWOULDBLOCK || errno == EAGAIN)
        return state_;
#endif
      return CGIState::kError;
    }

    response_ = CGIResponse{raw_response_};
    return CGIState::kWaitPid;
  }
}  // namespace cgi
