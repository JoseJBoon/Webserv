/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   EpollManager.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 15:42:09 by bewong        #+#    #+#                 */
/*   Updated: 2025/11/17 10:04:52 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef EPOLLMANAGER_HPP
#define EPOLLMANAGER_HPP

#include <atomic>
#include <functional>
#include <string>
#include <unordered_map>

std::atomic<bool> g_shutdown(false);

class EpollManager
{
  public:
    using EventCallback = std::function<void(uint32_t events)>;

    EpollManager();
    ~EpollManager();

    void addFd(int fd, uint32_t events, EventCallback cb);
    void modifyFd(int fd, uint32_t events);
    void removeFd(int fd);
    void eventLoop(void);

  private:
    int epFd_;
    std::unordered_map<int, EventCallback> callbacks_;
};
#endif  // EPOLLMANAGER_HPP_
