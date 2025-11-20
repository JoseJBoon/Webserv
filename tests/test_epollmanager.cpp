#define CATCH_CONFIG_MAIN
#include <fcntl.h>
#include <signal.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <atomic>
#include <cstring>
#include <iostream>

#include "EpollManager.hpp"
#include "catch_amalgamated.hpp"

void eventLoopOnce(EpollManager& manager, int timeout_ms = 10)
{
  constexpr int MAX_EVENTS = 64;
  struct epoll_event events[MAX_EVENTS];
  sigset_t waitMask;

  if (sigemptyset(&waitMask) < 0)
    throw std::runtime_error("sigemptyset failed");
  sigaddset(&waitMask, SIGTSTP);

  int n = epoll_pwait(manager.getEpFd(), events, MAX_EVENTS, timeout_ms, &waitMask);
  if (n < 0)
  {
    if (errno == EINTR)
      return;
    throw std::runtime_error("epoll_pwait failed");
  }

  for (int i = 0; i < n; i++)
  {
    int fd = events[i].data.fd;
    auto it = manager.getCallbacks().find(fd);
    if (it != manager.getCallbacks().end())
      it->second(events[i].events);
    else
      throw std::runtime_error("Event received for fd not registered in callbacks_");
  }
}

void drain_fd(int fd)
{
  char buf[1024];
  ssize_t n;
  while ((n = read(fd, buf, sizeof(buf))) > 0)
  {
  }
}

void makeNonBlocking(int fd)
{
  int flags = fcntl(fd, F_GETFL, 0);
  fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

TEST_CASE("EpollManager basic ADD/DEL", "[verbose]")
{
  EpollManager manager;

  int fds[2];
  REQUIRE(pipe(fds) == 0);
  int read_fd = fds[0];
  int write_fd = fds[1];

  makeNonBlocking(read_fd);
  makeNonBlocking(write_fd);

  std::cout << "[TEST] Adding read_fd " << read_fd << " with EPOLLIN\n";
  REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, [&](uint32_t) { std::cout << "[CALLBACK] EPOLLIN triggered\n"; }));

  std::cout << "[TEST] Trying to add same fd again (should throw)\n";
  try
  {
    manager.addFd(read_fd, EPOLLIN, nullptr);
  }
  catch (const std::exception& e)
  {
    std::cout << "[TEST] Caught exception: " << e.what() << "\n";
  }
  REQUIRE_THROWS(manager.addFd(read_fd, EPOLLIN, nullptr));

  std::cout << "[TEST] Removing read_fd " << read_fd << "\n";
  REQUIRE_NOTHROW(manager.removeFd(read_fd));

  std::cout << "[TEST] Removing same fd again (should throw)\n";
  try
  {
    manager.removeFd(read_fd);
  }
  catch (const std::exception& e)
  {
    std::cout << "[TEST] Caught exception: " << e.what() << "\n";
  }
  REQUIRE_THROWS(manager.removeFd(read_fd));

  close(read_fd);
  close(write_fd);
}

TEST_CASE("EpollManager callback execution", "[verbose]")
{
  EpollManager manager;

  int fds[2];
  REQUIRE(pipe(fds) == 0);
  int read_fd = fds[0];
  int write_fd = fds[1];

  makeNonBlocking(read_fd);
  makeNonBlocking(write_fd);

  std::atomic<int> callback_count{0};

  std::cout << "[TEST] Adding read_fd " << read_fd << " with EPOLLIN callback\n";
  REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN,
                                [&](uint32_t)
                                {
                                  char buf[128];
                                  ssize_t n = read(read_fd, buf, sizeof(buf));  // read one message at a time
                                  if (n > 0)
                                  {
                                    std::cout << "[CALLBACK] EPOLLIN triggered, read " << n << " bytes: '"
                                              << std::string(buf, n) << "'\n";
                                    callback_count.fetch_add(1);
                                  }
                                }));

  const char* msgs[] = {"HELLO1", "HELLO2", "HELLO3"};
  for (const auto& msg : msgs)
  {
    std::cout << "[TEST] Writing '" << msg << "' to pipe\n";
    write(write_fd, msg, strlen(msg));

    int tries = 0;
    int prev_count = callback_count.load();
    while (callback_count.load() == prev_count && tries++ < 200)
      eventLoopOnce(manager, 10);

    if (callback_count.load() == prev_count)
      std::cout << "[TEST] Warning: callback did not fire within timeout\n";
  }

  REQUIRE(callback_count.load() == 3);

  close(read_fd);
  close(write_fd);
}

TEST_CASE("EpollManager modifyFd", "[verbose]")
{
  EpollManager manager;

  int fds[2];
  REQUIRE(pipe(fds) == 0);
  int read_fd = fds[0];
  int write_fd = fds[1];

  makeNonBlocking(read_fd);
  makeNonBlocking(write_fd);

  std::atomic<int> callback_count{0};

  std::cout << "[TEST] Adding read_fd " << read_fd << " with EPOLLIN\n";
  REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN,
                                [&](uint32_t)
                                {
                                  char buf[128];
                                  ssize_t n = read(read_fd, buf, sizeof(buf));  // read one message
                                  if (n > 0)
                                  {
                                    std::cout << "[CALLBACK] Original EPOLLIN triggered, read " << n << " bytes: '"
                                              << std::string(buf, n) << "'\n";
                                    callback_count.fetch_add(1);
                                  }
                                }));

  std::cout << "[TEST] Modifying read_fd callback\n";
  REQUIRE_NOTHROW(manager.modifyFd(read_fd, EPOLLIN,
                                   [&](uint32_t)
                                   {
                                     char buf[128];
                                     ssize_t n = read(read_fd, buf, sizeof(buf));
                                     if (n > 0)
                                     {
                                       std::cout << "[CALLBACK] Modified EPOLLIN triggered, read " << n << " bytes: '"
                                                 << std::string(buf, n) << "'\n";
                                       callback_count.fetch_add(1);
                                     }
                                   }));

  const char* msgs[] = {"HELLO1", "HELLO2"};
  for (const auto& msg : msgs)
  {
    std::cout << "[TEST] Writing '" << msg << "' to write_fd to trigger modified callback\n";
    write(write_fd, msg, strlen(msg));

    int tries = 0;
    int prev_count = callback_count.load();
    while (callback_count.load() == prev_count && tries++ < 200)
      eventLoopOnce(manager, 10);

    if (callback_count.load() == prev_count)
      std::cout << "[TEST] Warning: modified callback did not fire within timeout\n";
  }

  REQUIRE(callback_count.load() == 2);

  close(read_fd);
  close(write_fd);
}
