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

CGI SetupCGI(void)
{
  FileSystem::path cgi_bin{FileSystem::current_path() / "tests/cgi-bin"};

  CGI cgi{cgi_bin, "cgi-bin"};
  REQUIRE_FALSE(cgi.HasError());

  return cgi;
}

TEST_CASE("Initialize cgi", "[cgi][!mayfail]")
{
  CGI cgi{SetupCGI()};
  auto& scripts = cgi.GetCgiScriptPaths();
  SECTION("Scripts are cached")
  {
    REQUIRE(scripts.size() == 3);
    REQUIRE(scripts.count("cgi-bin/hello_world.sh") == 1);
    REQUIRE(scripts.count("cgi-bin/say_goodbye.sh") == 1);
    REQUIRE(scripts.count("cgi-bin/level_1/cgi_script.sh") == 1);
  }
}
