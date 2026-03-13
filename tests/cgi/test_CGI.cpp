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

TEST_CASE("SetupCGIRoute - Script only", "[cgi]")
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

TEST_CASE("SetupCGIRoute - Script /w resource", "[cgi]")
{
  Path root{GetRoot()};
  Path target{"/cgi-bin/run.cgi/web/page/index.html"};
  Path script_path = root / "run.cgi";

  auto cgi_route = cgi::SetupCGIRoute(target, root, "/cgi-bin");

  REQUIRE(cgi_route.HasValue());
  REQUIRE(cgi_route.GetValue().script_ == script_path);
  REQUIRE(cgi_route.GetValue().resource_ == "/web/page/index.html");
  REQUIRE(cgi_route.GetValue().full_resource == "");
}

TEST_CASE("SetupCGIRoute - Script soft link", "[cgi]")
{
  Path root{GetRoot()};
  Path target{"/cgi-bin/exec_me.sh/sym_direct_response"};
  Path script_path = root / "run.cgi";

  auto cgi_route = cgi::SetupCGIRoute(target, root, "/cgi-bin");

  REQUIRE_FALSE(cgi_route.HasValue());
  REQUIRE(cgi_route.GetError() == CGIErrorCode::kScriptIsSymlinkError);
}

TEST_CASE("SetupCGIRoute - Script No Perms", "[cgi]")
{
  Path root{GetRoot()};
  Path target{"/cgi-bin/no_exec_perms.sh"};
  Path script_path = root / "run.cgi";

  auto cgi_route = cgi::SetupCGIRoute(target, root, "/cgi-bin");

  REQUIRE_FALSE(cgi_route.HasValue());
  REQUIRE(cgi_route.GetError() == CGIErrorCode::kScriptMissingPermissionsError);
}

TEST_CASE("SetupCGIRoute - Script not found", "[cgi]")
{
  Path root{GetRoot()};
  Path target{"/cgi-bin/lalallalalalalala/lalalalal/allalalalalalallaal/llalalala/lalalala.cgi"};
  Path script_path = root / "run.cgi";

  auto cgi_route = cgi::SetupCGIRoute(target, root, "/cgi-bin");

  REQUIRE_FALSE(cgi_route.HasValue());
  REQUIRE(cgi_route.GetError() == CGIErrorCode::kScriptNotFoundError);
}
