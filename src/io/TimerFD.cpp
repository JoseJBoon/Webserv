/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   TimerFD.cpp                                        :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/03/08 23:33:59 by jboon         #+#    #+#                 */
/*   Updated: 2026/03/09 00:18:55 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "io/TimerFD.hpp"

#include <sys/timerfd.h>
#include <time.h>

#include <cerrno>

#include "Expected.hpp"

Expected<TimerFD, int> TimerFD::Create(clockid_t clockid, int flags, time_t interval)
{
  struct timespec now;
  struct itimerspec new_value;

  if (clock_gettime(clockid, &now) == -1)
    return static_cast<int>(errno);

  // TODO: Is this correct?
  new_value.it_value.tv_sec = now.tv_sec + interval;
  new_value.it_value.tv_nsec = now.tv_nsec;

  new_value.it_interval.tv_sec = 0;
  new_value.it_interval.tv_nsec = 0;

  int fd = timerfd_create(clockid, flags);
  if (fd == -1)
    return static_cast<int>(errno);

  timerfd_settime(fd, 0, &new_value, NULL);

  return TimerFD(fd, clockid, interval);
}

TimerFD::TimerFD(int fd, clockid_t clockid, time_t interval) : SharedFD(fd), clockid_(clockid), interval_(interval) {}
