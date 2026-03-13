/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_CGI.cpp                                       :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/17 15:05:08 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/17 15:05:08 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <filesystem>

#include "catch_amalgamated.hpp"
#include "cgi/CGI.hpp"

namespace FileSystem = std::filesystem;
using namespace cgi;

namespace
{
  Path GetRoot(void)
  {
    try
    {
      return {FileSystem::current_path() / "tests/cgi-bin"};
    }
    catch (...)
    {
    }
    FAIL("Failed to retrieve root directory");
  }
}  // namespace

TEST_CASE("SetupCGIRoute", "[cgi]")
{
  Path root{GetRoot()};
  Path target{"/cgi-bin/run.cgi"};
  Path script_path = root / "run.cgi";

  auto cgi_route = cgi::SetupCGIRoute(target, root, "/cgi-bin");

  REQUIRE(cgi_route.HasValue());
  REQUIRE(cgi_route.GetValue().script_ == script_path);
  REQUIRE(cgi_route.GetValue().resource_ == "");
  REQUIRE(cgi_route.GetValue().full_resource == "");
}

// "/cgi-bin/hello_world.sh"

// failure
// Path url{"/cgi-bin/exec_me.sh"};
