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

#include <unistd.h>

#include "cgi/CGIRequest.hpp"
#include "cgi/CGIResponse.hpp"
#include "io/Socket.hpp"

class CGIProcess
{
  public:
    CGIProcess(void) = delete;
    CGIProcess(const CGIProcess& other) = default;
    CGIProcess(CGIProcess&& other) noexcept = default;
    ~CGIProcess(void) = default;

    CGIProcess& operator=(const CGIProcess& rhs) = delete;
    CGIProcess& operator=(CGIProcess&& rhs) noexcept = delete;

    static CGIProcess Fork(const CGIRequest& request) noexcept;
    static CGIProcess ScriptUnableToRun(void) noexcept;
    static CGIProcess ScriptNotFound(void) noexcept;

    bool IsParent(void) const noexcept;
    bool IsError(void) const noexcept;
    bool IsCompleted(void) const noexcept;
    void CloseSocket(void) noexcept;
    void Update(void);
    void WaitPid(void);  // Use a non-blocking way for wait.

    const CGIRequest& GetRequest(void) const noexcept;

  private:
    enum class CGIState
    {
      kNone,
      kSendRequest,
      kAwaitResponse,
      kWaitPid,
      kComplete
    };

    CGIProcess(pid_t child_pid, const CGIRequest& request);

    CGIState state_{CGIState::kNone};
    pid_t child_pid_{-1};
    Socket socket_;
    CGIRequest request_;
    CGIResponse response_;
};

#endif  // CGIPROCESS_H_
