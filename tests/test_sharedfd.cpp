#include "SharedFD.hpp"
#include "catch_amalgamated.hpp"
#include "fcntl.h"

void RequireAllFdsClosed(std::vector<int>& open_fds)
{
  for (std::size_t fd = 0; fd < open_fds.size(); ++fd)
  {
    CAPTURE(fd, open_fds[fd]);
    REQUIRE(open_fds[fd] == 0);
  }
}

TEST_CASE("Constructors and deconstructor", "[sharedfd]")
{
  const char* dummy_file = "tests/test_files/dummy_rw";
  (void)dummy_file;
  auto open_fds = SharedFD::GetSharedCountVector();

  RequireAllFdsClosed(open_fds);

  SECTION("Empty constructor")
  {
    SharedFD fd;
    REQUIRE(fd.GetFD() == -1);
    fd.Reset();
    REQUIRE(fd.GetFD() == -1);
  }

  SECTION("Copy/move/assign from and to empty sharedfd")
  {
    SharedFD empty;
    SharedFD copy_fd{empty};
    REQUIRE(empty.GetFD() == -1);
    REQUIRE(copy_fd.GetFD() == -1);

    SharedFD copyassign_fd;
    copyassign_fd = empty;
    REQUIRE(empty.GetFD() == -1);
    REQUIRE(copyassign_fd.GetFD() == -1);

    SharedFD move_fd{std::move(empty)};
    REQUIRE(empty.GetFD() == -1);
    REQUIRE(move_fd.GetFD() == -1);

    SharedFD moveassign_fd;
    moveassign_fd = std::move(empty);
    REQUIRE(empty.GetFD() == -1);
    REQUIRE(moveassign_fd.GetFD() == -1);
  }

  SECTION("Copy/move/assign from open sharedfd")
  {
    SharedFD dummy = SharedFD::Open(dummy_file, O_RDONLY, 0);
    REQUIRE(dummy.GetFD() != -1);
    REQUIRE(dummy.SharedCount() == 1);

    SECTION("Copy")
    {
      SharedFD copy{dummy};
      REQUIRE(copy.GetFD() != -1);
      REQUIRE(dummy.SharedCount() == 2);
      REQUIRE(copy.SharedCount() == 2);
    }

    SECTION("MOVE")
    {
      SharedFD move{dummy};
    }

    REQUIRE(dummy.SharedCount() == 1);
  }

  // TEST_CASE("Static interface", "[sharedfd]")
  // {
  //   // open
  //   // dup
  //   // dup2
  //   // pipe
  //   // socket
  //   // socketpair
  // }

  RequireAllFdsClosed(open_fds);
}

/*


    // copy/move/assignment of empty fd
    // single fd
    // copy
    // move
    // assignments


*/
