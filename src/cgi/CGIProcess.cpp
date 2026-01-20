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

#include "Logger.hpp"
#include "cgi/CGIRequest.hpp"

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
    process.socket_ = std::move(child_socket);
  else
    process.socket_ = std::move(parent_socket);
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

void CGIProcess::Update(void)
{
  switch (state_)
  {
    case CGIProcess::CGIState::kSendRequest:
      break;  // Send
    case CGIProcess::CGIState::kAwaitResponse:
      break;  // Recv
    case CGIProcess::CGIState::kWaitPid:
      break;
    default:
      break;  // <- Error
  }
}

/* ================================ PRIVATE ========================================= */

CGIProcess::CGIProcess(pid_t child_pid, const CGIRequest& request) : child_pid_(child_pid), request_(request) {}
