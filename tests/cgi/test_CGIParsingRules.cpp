/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_CGIParsingRules.cpp                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/24 17:21:57 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/24 23:44:52 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <string_view>

#include "catch_amalgamated.hpp"
#include "cgi/CGIParsingRules.hpp"

TEST_CASE("Valid IsToken", "[cgi]")
{
  auto token = GENERATE(as<std::string_view>{},
                        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                        "1234567890!#$%&'*+-.`^_{|}~",
                        "a", "token.without.spaces");

  INFO(token);
  REQUIRE(cgi::IsToken(token));
}

TEST_CASE("Invalid IsToken", "[cgi]")
{
  auto token =
      GENERATE(as<std::string_view>{}, "", " ", "          ", "\n", "a\x02hello", "token with spaces", "token         ",
               "token ", "         token", " token", "\a\a\a\a\a\a\atoken", "token\x06\x06\x06\x06", "token\ntoken",
               "token\ttoken", "token token", "token?token", "token=token");

  INFO(token);
  REQUIRE_FALSE(cgi::IsToken(token));
}

TEST_CASE("Valid IsQuotedString", "[cgi]")
{
  auto quoted_string = GENERATE(as<std::string_view>{}, "\"\"", "\"hello world\"", "\"\t\"", "\" \"", "\"''\"",
                                "\"             \"", "\"\t\t\t\"", "\"HelloWorld\"");

  INFO(quoted_string);
  REQUIRE(cgi::IsQuotedString(quoted_string));
}

TEST_CASE("Invalid IsQuotedString", "[cgi]")
{
  auto quoted_string =
      GENERATE(as<std::string_view>{}, "", "hello, world", "\"hello world", "hello world\"", "\"", "\"\"\"", "\"\"\"\"",
               "\"hello\nworld\"", "\"'\n'\"", "\"\a\ahello world\"", "\"hello\a\"", "''", "'Hello, World'",
               "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"", "\"\"\"\"\"\"\"\"\"\"");

  INFO(quoted_string);
  REQUIRE_FALSE(cgi::IsQuotedString(quoted_string));
}
