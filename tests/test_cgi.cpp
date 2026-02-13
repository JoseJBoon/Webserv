/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_cgi.cpp                                       :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/10 14:55:36 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/10 14:55:38 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <exception>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <optional>

#include "catch_amalgamated.hpp"
#include "cgi/CGI.hpp"

namespace FileSystem = std::filesystem;
using namespace cgi;

std::optional<FileSystem::path> ChangeCurrentDirectory(FileSystem::path relative_directory)
{
  FileSystem::path old_path{FileSystem::current_path()};
  FileSystem::path next_path;

  try
  {
    // old_path = FileSystem::current_path();
    next_path = old_path / relative_directory;
    FileSystem::current_path(next_path);

    std::cout << "A " << old_path << "\nA " << next_path << std::endl;
  }
  catch (const std::exception& ex)
  {
    std::cout << "B " << old_path << "\nB " << next_path << std::endl;
    CAPTURE(old_path, next_path, ex);
    FileSystem::current_path(old_path);
    FAIL("Failed to change the current directory!");
    return std::nullopt;
  }
  return {old_path};
}

TEST_CASE("Initialize cgi", "[cgi]")
{
  // FileSystem::current_path("/home/jboon/projects/Webserv/");
  // FAIL("STOP");
  auto previous_of_what_was_the_current = ChangeCurrentDirectory("tests/cgi-bin");
  REQUIRE(previous_of_what_was_the_current.has_value());

  std::cout << "T " << previous_of_what_was_the_current.value() << std::endl;

  CGI cgi{};
  auto scripts = cgi.GetCgiScriptPaths();
  SECTION("HAHA")
  {
    REQUIRE(scripts.count("./cgi-bin/dummy.sh") == 2);
  }

  std::cout << "E " << previous_of_what_was_the_current.value() << std::endl;
  INFO(previous_of_what_was_the_current.value());
  FileSystem::current_path(previous_of_what_was_the_current.value());
  REQUIRE(previous_of_what_was_the_current.has_value());
}
