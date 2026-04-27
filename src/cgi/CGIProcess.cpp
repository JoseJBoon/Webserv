/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIProcess.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/20 15:28:01 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/27 09:57:01 by jboon         ########   odam.nl         */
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
#include <utility>

#include "cgi/CGIParser.hpp"
#include "cgi/CGIRequest.hpp"
#include "cgi/CGIResponse.hpp"
#include "io/Socket.hpp"

namespace cgi
{
  CGIProcess::CGIProcess(pid_t child_pid, CGIRequest&& request, std::pair<Socket, Socket>&& sockets) noexcept
      : child_pid_(child_pid), request_(std::move(request))
  {
    if (child_pid_ == -1)
    {
      state_ = CGIState::kError;
    }
    else if (child_pid_ == 0)
    {
      socket_ = std::move(sockets.second);
      state_ = CGIState::kIsChild;
    }
    else
    {
      socket_ = std::move(sockets.first);
      state_ = CGIState::kRunning;
    }
  }

  CGIProcess::CGIProcess(CGIProcess&& other) noexcept
      : state_(std::exchange(other.state_, CGIState::kNone)),
        child_pid_(std::exchange(other.child_pid_, -1)),
        wait_status_(std::exchange(other.wait_status_, -1)),
        socket_(std::move(other.socket_)),
        body_(std::move(other.body_)),
        request_(std::move(other.request_)),
        response_(std::move(other.response_))
  {
  }

  CGIProcess::~CGIProcess(void)
  {
    if (child_pid_ > 0)
    {
      KillChild();
      WaitPid(true);
    }
  }

  bool CGIProcess::operator<(const CGIProcess& rhs) const noexcept
  {
    return socket_.GetFD() < rhs.socket_.GetFD();
  }

  bool CGIProcess::operator==(const CGIProcess& rhs) const noexcept
  {
    return socket_.GetFD() == rhs.socket_.GetFD();
  }

  bool operator<(const CGIProcess& lhs, const CGIProcess& rhs) noexcept
  {
    return lhs.socket_.GetFD() < rhs.socket_.GetFD();
  }

  bool operator<(const CGIProcess& lhs, const int rhs) noexcept
  {
    return lhs.socket_.GetFD() < rhs;
  }

  bool operator<(const int lhs, const CGIProcess& rhs) noexcept
  {
    return lhs < rhs.socket_.GetFD();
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

  CGIProcess::ReturnState CGIProcess::WaitPid(bool wait_for_child) noexcept
  {
    if (child_pid_ == -1)
      return ReturnState::kDone;

    errno = 0;
    int options = wait_for_child ? 0 : WNOHANG;
    pid_t waited_on = waitpid(child_pid_, &wait_status_, options);
    if (waited_on == -1 && errno != EINTR)
    {
      child_pid_ = -1;
      state_ = CGIState::kError;
      return ReturnState::kFail;
    }

    if (waited_on == child_pid_)
    {
      child_pid_ = -1;
      state_ = CGIState::kComplete;
      return ReturnState::kDone;
    }

    state_ = CGIState::kWaitPid;
    return ReturnState::kOk;
  }

  bool CGIProcess::KillChild(void) noexcept
  {
    if (child_pid_ == -1)
      return false;
    return kill(-child_pid_, SIGKILL) == 0;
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

  CGIProcess::CGIState CGIProcess::GetState(void) const noexcept
  {
    return state_;
  }

  int CGIProcess::GetWaitStatus(void) const noexcept
  {
    if (WIFEXITED(wait_status_))
      return WEXITSTATUS(wait_status_);
    if (WIFSIGNALED(wait_status_))
      return 128 + WTERMSIG(wait_status_);
    return wait_status_;
  }

  CGIProcess::ReturnState CGIProcess::SendRequest(void) noexcept
  {
    std::size_t& leftover = request_.GetLeftover();
    if (leftover > 0)
    {
      ssize_t bytes = socket_.Send(request_.GetBody(), leftover, MSG_DONTWAIT);
      if (bytes == -1)
      {
        state_ = CGIState::kError;
        return ReturnState::kFail;
      }
    }

    if (leftover == 0)
    {
      socket_.Shutdown(Socket::ShutdownState::kShutWr);
      return ReturnState::kDone;
    }

    return ReturnState::kOk;
  }

  CGIProcess::ReturnState CGIProcess::AwaitResponse(void) noexcept
  {
    ssize_t bytes = socket_.Recv(body_, MSG_DONTWAIT);
    if (bytes == -1)
    {
      state_ = CGIState::kError;
      return ReturnState::kFail;
    }

    if (bytes > 0)
    {
      return ReturnState::kOk;
    }

    std::optional<CGIResponse> response{CGIParser::Parse(body_)};
    if (response.has_value())
    {
      response_ = std::move(response.value());
    }
    else
    {
      response_ = CGIResponse({500, "Internal Server Error"}, "Internal Server Error");
    }
    if (request_.IsClosedConnection())
    {
      response_.EmplaceHeader("Connection", "close");
    }
    socket_.Shutdown(Socket::ShutdownState::kShutRd);
    state_ = CGIState::kWaitPid;
    return ReturnState::kDone;
  }
}  // namespace cgi
