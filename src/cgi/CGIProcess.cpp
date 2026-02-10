/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIProcess.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/20 15:28:01 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/20 15:28:45 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CGIProcess.hpp"

#include <sys/socket.h>
#include <unistd.h>

#include <exception>
#include <utility>

#include "Logger.hpp"
#include "cgi/CGIRequest.hpp"
#include "io/SharedFD.hpp"
#include "io/Socket.hpp"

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

CGIProcess CGIProcess::Fork(const CGIRequest& request) noexcept
{
  Socket parent_socket, child_socket;
  try
  {
    std::tie(parent_socket, child_socket) = Socket::SocketPair(AF_UNIX, SOCK_STREAM, 0);
  }
  catch (const std::exception ex)
  {
    Logger::Log(LogLevel::ERROR, "Failed to create socket pair for CGI: {}", ex.what());
    return ScriptUnableToRun();
  }

  CGIProcess process{fork(), std::move(request)};
  if (process.IsError())
  {
    Logger::Log(LogLevel::ERROR, "Failed to fork a new process for CGI");
    return ScriptUnableToRun();
  }

  if (process.IsParent())
    process.socket_ = std::move(parent_socket);
  else
  {
    process.socket_ = std::move(child_socket);
  }

  return process;
}

CGIProcess CGIProcess::ScriptUnableToRun(void) noexcept
{
  return {-1, {}};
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
    case CGIProcess::CGIState::kSendRequest:
      SendRequest();
      break;
    case CGIProcess::CGIState::kAwaitResponse:
      break;  // Recv
    case CGIProcess::CGIState::kWaitPid:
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

CGIProcess::CGIProcess(CGIProcess::CGIState error_state) : state_(error_state) {}

void CGIProcess::SendRequest(void) noexcept
{
  std::size_t& leftover = request_.GetLeftover();
  ssize_t bytes = socket_.Send(request_.GetBody(), leftover, MSG_DONTWAIT);

  if (bytes < 1)
    state_ = CGIProcess::CGIState::kError;
  else if (leftover == 0)
    state_ = CGIState::kAwaitResponse;
}

void CGIProcess::AwaitResponse(void) noexcept
{
  ssize_t bytes = socket_.Recv(raw_response_, MSG_DONTWAIT);
  if (bytes == -1)
  {
    state_ = CGIProcess::CGIState::kError;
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
