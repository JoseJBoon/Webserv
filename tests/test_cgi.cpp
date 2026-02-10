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

#include "catch_amalgamated.hpp"
#include "cgi/CGI.hpp"

TEST_CASE("Initialize cgi", "[cgi]")
{
  CGI cgi{};

  auto scripts = cgi.GetCgiScriptPaths();
  REQUIRE(scripts.count("cgi-bin") == 2);
}
