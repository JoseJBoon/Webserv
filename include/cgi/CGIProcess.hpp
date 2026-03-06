/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIProcess.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/20 15:08:10 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/20 15:08:58 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGIPROCESS_H_
#define CGIPROCESS_H_

#include <bits/types/error_t.h>
#include <unistd.h>

#include <utility>

#include "Expected.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIRequest.hpp"
#include "cgi/CGIResponse.hpp"
#include "io/Socket.hpp"

namespace cgi
{
  class CGIProcess
  {
    public:
      CGIProcess(void) = delete;
      CGIProcess(const CGIProcess& other) = delete;
      CGIProcess(CGIProcess&& other) noexcept;
      ~CGIProcess(void);

      CGIProcess& operator=(const CGIProcess& rhs) = delete;
      CGIProcess& operator=(CGIProcess&& rhs) noexcept;

      static std::pair<SharedFD, SharedFD> RedirectStandardIO(const Socket& socket);
      static Expected<CGIProcess, CGIErrorCode> Fork(CGIRequest&& request) noexcept;

      enum class CGIState
      {
        kNone,
        kSendRequest,
        kAwaitResponse,
        kWaitPid,
        kComplete,
        kError,
      };

      bool IsParent(void) const noexcept;
      bool IsError(void) const noexcept;
      bool IsCompleted(void) const noexcept;
      void CloseSocket(void) noexcept;
      CGIProcess::CGIState Update(void) noexcept;
      CGIState SendRequest(void) noexcept;
      CGIState AwaitResponse(void) noexcept;
      CGIState WaitPid(bool wait_for_child = false) noexcept;  // Use a non-blocking way for wait
      bool KillChild(void) noexcept;

      const Socket& GetSocket(void) const noexcept;
      const CGIRequest& GetRequest(void) const noexcept;
      const CGIResponse& GetResponse(void) const noexcept;
      CGIState GetState(void) const noexcept;
      int GetWaitStatus(void) const noexcept;

    private:
      CGIProcess(pid_t child_pid, CGIRequest&& request) noexcept;

      CGIState state_{CGIState::kNone};
      pid_t child_pid_{-1};
      int wait_status_{-1};
      Socket socket_;
      CGIRequest request_;
      std::string raw_response_;
      CGIResponse response_;
  };
}  // namespace cgi

#endif  // CGIPROCESS_H_
