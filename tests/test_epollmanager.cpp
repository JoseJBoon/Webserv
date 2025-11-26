#include <fcntl.h>
#include <sys/epoll.h>
#include <unistd.h>

#include <atomic>
#include <csignal>
#include <cstring>
#include <stdexcept>
#include <thread>

#include "EpollManager.hpp"
#include "catch_amalgamated.hpp"

// Helpers
static void eventLoopOnce(EpollManager& manager, int timeout_ms = 10)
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
      it->second(manager, events[i]);
    else
      throw std::runtime_error("Event received for fd not registered in callbacks_");
  }
}

static int makeNonBlocking(int fd)
{
  int flags = fcntl(fd, F_GETFL, 0);
  return (fcntl(fd, F_SETFL, flags | O_NONBLOCK));
}

static bool waitFor(std::atomic<bool>& flag, int ms = 200) {
    auto start = std::chrono::steady_clock::now();
    while (!flag.load() && 
           std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - start).count() < ms) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return flag.load();
}

TEST_CASE("Basic Operations", "[EpollManager]")
{
  /* SETUP */
  std::atomic<int> n{0};

  EpollManager manager;
  int fds[2];
  REQUIRE(pipe(fds) == 0);

  int read_fd = fds[0];
  // int write_fd = fds[1];  // not used in this test

  auto& callbacks = manager.getCallbacks();
  REQUIRE(callbacks.size() == 0);
  /* END SETUP */

  SECTION("ADD")
  {
    std::atomic<bool> called{false};
    auto in_callback = [&](EpollManager&, const struct epoll_event& ev)
    {
      REQUIRE(ev.events & EPOLLIN);
      called = true;
      n = 1;
    };

    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, in_callback));
    REQUIRE(callbacks.size() == 1);

	// check if a new entry has been added
    auto it = callbacks.find(read_fd);
    REQUIRE(it != callbacks.end());

    struct epoll_event fake_ev{};
    fake_ev.data.fd = read_fd;
    fake_ev.events = EPOLLIN;

    auto& callback = it->second;
    callback(manager, fake_ev);

    REQUIRE(called.load() == true);
    REQUIRE(n == 1);
  }

  SECTION("ADD WITH NULLPTR CALLBACK")
  {
    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, nullptr));
    REQUIRE(callbacks.size() == 1);

    auto it = callbacks.find(read_fd);
    REQUIRE(it != callbacks.end());
    REQUIRE(it->second == nullptr);
  }

  SECTION("ADD DUPLICATE FD")
  {
    auto cb = [&](EpollManager&, const struct epoll_event&) { n = 1; };
    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, cb));
    REQUIRE(callbacks.size() == 1);

    REQUIRE_THROWS_AS(manager.addFd(read_fd, EPOLLIN, cb), std::runtime_error);
    REQUIRE(errno == EEXIST);
  }

  SECTION("MOD FD EVENT")
  {
    auto cb_in = [&](EpollManager&, const struct epoll_event&) { n = 2; };
    auto cb_mod = [&](EpollManager&, const struct epoll_event&) { n = 4; };

    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, cb_in));
    REQUIRE(callbacks.size() == 1);
    REQUIRE_NOTHROW(manager.modifyFd(read_fd, EPOLLIN, cb_mod));

    auto it = callbacks.find(read_fd);
    REQUIRE(it != callbacks.end());

    struct epoll_event fake_ev{};
    fake_ev.data.fd = read_fd;
    fake_ev.events = EPOLLOUT;

    it->second(manager, fake_ev);
    REQUIRE(n == 4);
  }

  SECTION("MOD UNKNOWN FD")
  {
    auto cb_mod = [&](EpollManager&, const struct epoll_event&) { n = 4; };
    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, cb_mod));
    REQUIRE(callbacks.size() == 1);

    REQUIRE_THROWS_AS(manager.modifyFd(213, EPOLLIN, cb_mod), std::runtime_error);
    REQUIRE(callbacks.size() == 1);
  }

  SECTION("MOD WITH NULLPTR CALLBACK")
  {
    auto cb_in = [&](EpollManager&, const struct epoll_event&) { n = 1; };
    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, cb_in));
    REQUIRE(callbacks.size() == 1);

    // modify with nullptr callback
    REQUIRE_NOTHROW(manager.modifyFd(read_fd, EPOLLIN));
    REQUIRE(callbacks.size() == 1);
  }

  SECTION("REMOVE FD")
  {
    auto cb_in = [&](EpollManager&, const struct epoll_event&) { n = 1; };
    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, cb_in));
    REQUIRE(callbacks.size() == 1);

    REQUIRE_NOTHROW(manager.removeFd(read_fd));
    REQUIRE(callbacks.size() == 0);
  }

  SECTION("REMOVE NON EXISTING FD")
  {
    auto cb_in = [&](EpollManager&, const struct epoll_event&) { n = 1; };
    REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, cb_in));
    REQUIRE(callbacks.size() == 1);

    REQUIRE_THROWS_AS(manager.removeFd(218), std::runtime_error);
    REQUIRE(callbacks.size() == 1);
  }

  close(read_fd);
}

TEST_CASE("Epoll eventLoop once", "[EpollManager]")
{
  const std::size_t max_buf_size = 128;
  char buf[max_buf_size];
  std::memset(buf, 0, max_buf_size);

  EpollManager manager;

  int fds[2];
  REQUIRE(pipe(fds) == 0);

  int read_fd = fds[0];
  int write_fd = fds[1];

  REQUIRE(makeNonBlocking(read_fd) != -1);
  REQUIRE(makeNonBlocking(write_fd) != -1);

  int status = 0;
  std::atomic<bool> read_called{false};
  std::atomic<bool> write_called{false};

  auto read_callback = [&](EpollManager&, const struct epoll_event& ev)
  {
    REQUIRE(ev.events & EPOLLIN);
    status = read(read_fd, buf, max_buf_size);
    read_called = true;
  };

  auto write_callback = [&](EpollManager&, const struct epoll_event& ev)
  {
    REQUIRE(ev.events & EPOLLOUT);
    status = write(write_fd, "Hello, World!", 14);
    write_called = true;
  };

  REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, read_callback));
  REQUIRE_NOTHROW(manager.addFd(write_fd, EPOLLOUT, write_callback));

  SECTION("READ/WRITE USING PIPE")
  {
    eventLoopOnce(manager, 50);
    REQUIRE(write_called.load() == true);
    REQUIRE(status == 14);

    manager.removeFd(write_fd);
    write_called = false;

    while (read(read_fd, buf, max_buf_size) > 0)
    {
    }
    std::memset(buf, 0, max_buf_size);
    read_called = false;
    status = 0;

    const char* msg = "hello";
    REQUIRE(write(write_fd, msg, 6) == 6);

    eventLoopOnce(manager, 50);
    REQUIRE(read_called.load() == true);
    REQUIRE(status == 6);
    REQUIRE(std::strncmp(buf, "hello", 5) == 0);
  }

  close(read_fd);
  close(write_fd);
}

TEST_CASE("Epoll eventLoop full run", "[EpollManager]")
{
  const std::size_t max_buf_size = 128;
  char buf[max_buf_size] = {0};

  EpollManager manager;

  int fds[2];
  REQUIRE(pipe(fds) == 0);

  int read_fd = fds[0];
  int write_fd = fds[1];

  REQUIRE(makeNonBlocking(read_fd) != -1);
  REQUIRE(makeNonBlocking(write_fd) != -1);

  std::atomic<bool> write_ready{false};
  std::atomic<bool> read_ready{false};

  auto write_callback = [&](EpollManager&, const struct epoll_event& ev)
  {
    REQUIRE(ev.events & EPOLLOUT);
    write_ready = true;
  };

  auto read_callback = [&](EpollManager&, const struct epoll_event& ev)
  {
    REQUIRE(ev.events & EPOLLIN);
    int n = read(read_fd, buf, max_buf_size);
    REQUIRE(n > 0);
    read_ready = true;
    g_shutdown = true;
  };

  REQUIRE_NOTHROW(manager.addFd(write_fd, EPOLLOUT, write_callback));
  REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, read_callback));

  g_shutdown = false;
  std::thread loop_thread([&]() { manager.eventLoop(); });

  INFO("Waiting for write-ready (EPOLLOUT)...");
  REQUIRE(waitFor(write_ready));

  REQUIRE(write(write_fd, "dummy", 5) == 5);

  INFO("Waiting for read-ready (EPOLLIN)...");
  REQUIRE(waitFor(read_ready));

  loop_thread.join();

  REQUIRE(write_ready.load() == true);
  REQUIRE(read_ready.load() == true);
  REQUIRE(std::strncmp(buf, "dummy", 5) == 0);

  close(read_fd);
  close(write_fd);
}

TEST_CASE("Destructor behavior", "[EpollManager]") {
    std::atomic<int> callback_count{0};
    int fds[2] = {-1, -1};
    
    {
        EpollManager manager;
        REQUIRE(pipe(fds) == 0);
        int read_fd = fds[0];
        int write_fd = fds[1];
        
        auto callback = [&](EpollManager& , const struct epoll_event&) {
            callback_count++;
        };
        
        REQUIRE_NOTHROW(manager.addFd(read_fd, EPOLLIN, callback));
        REQUIRE_NOTHROW(manager.addFd(write_fd, EPOLLOUT, callback));
        
        close(read_fd);
        close(write_fd);
        fds[0] = fds[1] = -1;
    } // manager is destroyed here
    
    // Callbacks should not be called after manager is destroyed
    REQUIRE(callback_count.load() == 0);
    
    // Cleanup in case of test failure
    if (fds[0] != -1) close(fds[0]);
    if (fds[1] != -1) close(fds[1]);
}
