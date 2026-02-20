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
    std::pair<Socket, Socket> pair;
    try
    {
      pair = Socket::SocketPair(AF_UNIX, SOCK_STREAM, 0);
    }
    catch (const std::exception& ex)
    {
      return CGIErrorCode::kSocketPairError;
    }

    CGIProcess process{::fork(), std::move(request)};
    if (process.child_pid_ == -1)
      return CGIErrorCode::kForkError;

    if (process.IsParent())
    {
      if (process.GetRequest().GetBody().empty())
        process.state_ = CGIState::kAwaitResponse;
      else
        process.state_ = CGIState::kSendRequest;
      process.socket_ = std::move(pair.first);
    }
    else
    {
      process.state_ = CGIState::kAwaitResponse;
      process.socket_ = std::move(pair.second);
    }
    return process;
  }

  /* ================================ PUBLIC ========================================== */

  CGIProcess::CGIProcess(CGIProcess&& other) noexcept
  {
    state_ = std::exchange(other.state_, CGIState::kNone);
    child_pid_ = std::exchange(other.child_pid_, -1);
    wait_status_ = std::exchange(other.wait_status_, -1);
    socket_ = std::move(other.socket_);
    request_ = std::move(other.request_);
    raw_response_ = std::move(other.raw_response_);
    response_ = std::move(other.response_);
  }

  CGIProcess::~CGIProcess(void)
  {
    Logger::Log(LogLevel::LDEBUG, "~CGIProcess() => {}", child_pid_);
    // Cannot have a copy constructor because of this..........
    if (child_pid_ > 0)
    {
      KillChild();
      WaitPid(true);
    }
  }

  CGIProcess& CGIProcess::operator=(CGIProcess&& rhs) noexcept
  {
    if (this == &rhs)
      return *this;

    state_ = std::exchange(rhs.state_, CGIState::kNone);
    child_pid_ = std::exchange(rhs.child_pid_, -1);
    wait_status_ = std::exchange(rhs.wait_status_, -1);
    socket_ = std::move(rhs.socket_);
    request_ = std::move(rhs.request_);
    raw_response_ = std::move(rhs.raw_response_);
    response_ = std::move(rhs.response_);
    return *this;
  }

  bool CGIProcess::IsParent(void) const noexcept
  {
    return child_pid_ > 0;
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
        Logger::Log(LogLevel::LDEBUG, "SendRequest: {}", static_cast<int>(state_));
        break;
      case CGIState::kAwaitResponse:
        state_ = AwaitResponse();
        Logger::Log(LogLevel::LDEBUG, "AwaitResponse: {}", static_cast<int>(state_));
        break;
      case CGIState::kWaitPid:
        state_ = WaitPid();
        Logger::Log(LogLevel::LDEBUG, "WaitPid: {}", static_cast<int>(state_));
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

  CGIProcess::CGIProcess(pid_t child_pid, CGIRequest&& request) noexcept : child_pid_(child_pid), request_(request) {}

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
    Logger::Log(LogLevel::LDEBUG, "bytes read! {}", bytes);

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
    Logger::Log(LogLevel::LDEBUG, "IS IT VALID? {}!", response_.IsValid());
    return CGIState::kWaitPid;
  }
}  // namespace cgi
