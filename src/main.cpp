/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   main.cpp                                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/13 17:24:28 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/17 12:55:16 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <string.h>

#include <atomic>
#include <csignal>
#include <iostream>
#include <thread>

#include "EpollManager.hpp"
std::atomic<bool> g_shutdown(false);

void signalHandler(int sig)
{
  if (sig == SIGINT || sig == SIGTERM) g_shutdown.store(true);
}

void setupSignals()
{
  struct sigaction sa;
  sa.sa_handler = signalHandler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGINT, &sa, nullptr);
  sigaction(SIGTERM, &sa, nullptr);
  sigaction(SIGTSTP, &sa, nullptr);
}

int main(void)
{
  setupSignals();
  std::cout << "Testing EpollManager..." << std::endl;

  EpollManager epoll;

  int pipefd[2];
  if (pipe(pipefd) < 0)
  {
    perror("pipe");
    return 1;
  }

  int read_fd = pipefd[0];
  int write_fd = pipefd[1];

  bool callback_called = false;

  // Add fd with EPOLLIN
  epoll.addFd(read_fd, EPOLLIN,
              [&](uint32_t events)
              {
                if (events & EPOLLIN)
                {
                  char buf[128];
                  ssize_t n = read(read_fd, buf, sizeof(buf) - 1);
                  if (n > 0)
                  {
                    buf[n] = '\0';
                    std::cout << "EPOLLIN caught: " << buf;
                  }
                  callback_called = true;
                }
              });

  // Write to pipe to trigger EPOLLIN
  const char* msg = "Hello I am here!\n";
  write(write_fd, msg, strlen(msg));

  while (!callback_called)
  {
    epoll.eventLoop();
  }

  // Test modifyFd: change to EPOLLOUT
  epoll.modifyFd(read_fd, EPOLLOUT,
                 [&](uint32_t events)
                 {
                   if (events & EPOLLOUT)
                   {
                     std::cout << "EPOLLOUT triggered" << std::endl;
                   }
                 });

  // Test removeFd
  epoll.removeFd(read_fd);
  std::cout << "removeFd successful" << std::endl;

  close(read_fd);
  close(write_fd);

  std::cout << "Test finished." << std::endl;
  return 0;
}
