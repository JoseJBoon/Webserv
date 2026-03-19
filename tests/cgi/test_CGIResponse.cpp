/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_CGIResponse.cpp                               :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/17 15:05:13 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/17 15:05:14 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <string>
#include <string_view>

#include "catch_amalgamated.hpp"
#include "cgi/CGIParser.hpp"
#include "cgi/CGIResponse.hpp"

using namespace cgi;
using CGIHeaders = std::unordered_map<std::string, std::string>;

namespace
{
  bool HasHeaderEntry(const CGIHeaders& headers, const char* key, const char* value)
  {
    return headers.count(key) == 1 && headers.at(key) == value;
  }
}  // namespace

TEST_CASE("yeah", "[cgi][CGIResponse]")
{
  FAIL("BOOO!");
}
