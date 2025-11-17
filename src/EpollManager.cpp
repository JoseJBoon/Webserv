/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   EpollManager.cpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 15:42:18 by bewong        #+#    #+#                 */
/*   Updated: 2025/11/17 10:04:57 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "EpollManager.hpp"
#include <sys/epoll.h>
#include <iostream>
#include <unistd.h>
#include <fcntl.h>
#include <csignal>

EpollManager::EpollManager(void)
{
	epFd_ = epoll_create1(0);
	if (epFd_ < 0)
		throw std::runtime_error("Failed to create epoll");
}

EpollManager::~EpollManager(void)
{
	close(epFd_);
}

void	EpollManager::addFd(int fd, uint32_t events, EventCallback cb)
{
	struct epoll_event	ev;

	ev.data.fd = fd;
	ev.events = events;
	if (epoll_ctl(epFd_, EPOLLIN, fd, &ev) < 0)
		throw std::runtime_error("epoll_ctl ADD failed");
	callbacks_[fd] = cb;
}

void	EpollManager::modifyFd(int fd, uint32_t events)
{
	struct epoll_event	ev;
	
	ev.data.fd = fd;
	ev.events = events;

}

void	EpollManager::removeFd(int fd)
{
	epoll_ctl(epFd_, EPOLL_CTL_DEL, fd, nullptr);
	callbacks_.erase(fd);
}

void	EpollManager::eventLoop(void)
{
	constexpr int		MAX_EVENTS = 64;
	struct epoll_event	events[MAX_EVENTS];
	sigset_t			waitMask;

	sigemptyset(&waitMask);
	while(!g_shutdown.load())
	{
		int n = epoll_pwait(epFd_, events, MAX_EVENTS, -1, &waitMask);
		if (n < 0)
				continue ; // EINTR from signal loop again, check shutdown
			for (int i = 0; i < n; i++)
			{
				int fd = events[i].data.fd;
				auto it = callbacks_.find(fd);
				if (it != callbacks_.end())
					it->second(events[i].events);
			}
	}
}
