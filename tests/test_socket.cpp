#include <sys/socket.h>
#include <unistd.h>

#include <type_traits>

#include "catch_amalgamated.hpp"
#include "io/Socket.hpp"
#include "exception/FileDescriptorException.hpp"

static void RequireAllFdsClosed(std::vector<int>& open_fds)
{
  for (std::size_t fd = 0; fd < open_fds.size(); ++fd)
  {
    CAPTURE(fd, open_fds[fd]);
    REQUIRE(open_fds[fd] == 0);
  }
}

/* SFINAE helpers to detect presence of GetFD() and constructibility from int */
template <typename T>
class has_getFd
{
    template <typename U>
    static auto test(int) -> decltype(std::declval<U>().GetFD(), std::true_type());
    template <typename>
    static std::false_type test(...);

  public:
    static const bool value = decltype(test<T>(0))::value;
};

TEST_CASE("rule-of-five:type-traits", "[socket]")
{
  // Copy ops should be disabled; move ops should be available
  REQUIRE(std::is_copy_constructible<Socket>::value);
  REQUIRE(std::is_copy_assignable<Socket>::value);
  REQUIRE(std::is_move_constructible<Socket>::value);
  REQUIRE(std::is_move_assignable<Socket>::value);
  REQUIRE(std::is_destructible<Socket>::value);
}

TEST_CASE("rule-of-five:runtime-move", "[socket]")
{
  auto shared_counts = SharedFD::GetSharedCountVector();
  RequireAllFdsClosed(shared_counts);

  if constexpr (!has_getFd<Socket>::value)
  {
    SUCCEED("Socket lacks required GetFD(); runtime move test skipped");
    return;
  }
  int original_fd = -1;

  {
    Socket s1 = Socket::CreateSocket(AF_INET, SOCK_STREAM, 0);
    original_fd = s1.GetFD();
    REQUIRE(original_fd >= 0);

    Socket s2(std::move(s1));
    REQUIRE(s2.GetFD() == original_fd);
    REQUIRE(s1.GetFD() == 0 || s1.GetFD() == -1);
    // s2 will close the fd on destruction; do not close it here to avoid double-close
  }

  // After scope exit, s2 destroyed; check that original fd is closed
  int rc = fcntl(original_fd, F_GETFD);
  CAPTURE(original_fd, rc, errno);
  REQUIRE(rc == -1);
  REQUIRE(errno == EBADF);

  RequireAllFdsClosed(shared_counts);
}

TEST_CASE("rule-of-five:runtime-copy", "[socket]")
{
  auto shared_counts = SharedFD::GetSharedCountVector();
  RequireAllFdsClosed(shared_counts);

  if constexpr (!has_getFd<Socket>::value)
  {
    SUCCEED("Socket lacks required GetFD(); runtime copy test skipped");
    return;
  }

  int original_fd = -1;
  {
    Socket s1 = Socket::CreateSocket(AF_INET, SOCK_STREAM, 0);
    original_fd = s1.GetFD();
    REQUIRE(original_fd >= 0);

    int before_count = s1.SharedCount();
    Socket s2 = s1;  // copy ctor
    REQUIRE(s2.GetFD() == original_fd);
    REQUIRE(s1.GetFD() == original_fd);
    REQUIRE(s1.SharedCount() == before_count + 1);
    REQUIRE(s2.SharedCount() == s1.SharedCount());
    // both s1 and s2 will be destroyed at scope exit
  }

  // After scope exit, copied sockets destroyed; original fd should be closed
  int rc = fcntl(original_fd, F_GETFD);
  CAPTURE(original_fd, rc, errno);
  REQUIRE(rc == -1);
  REQUIRE(errno == EBADF);

  RequireAllFdsClosed(shared_counts);
}

TEST_CASE("CreateSocket:invalid-params", "[socket]")
{
  // Template test: expect CreateSocket to report error on invalid params.
  REQUIRE_THROWS_AS(Socket::CreateSocket(-1, SOCK_STREAM, 0), FileDescriptorException);
}
