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
               "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"", "\"\"\"\"\"\"\"\"\"\"", "Hello\aWorld");

  INFO(quoted_string);
  REQUIRE_FALSE(cgi::IsQuotedString(quoted_string));
}

TEST_CASE("Valid IsText", "[cgi]")
{
  auto text =
      GENERATE(as<std::string_view>{}, "a", "hello world", " ", "'\"~,./<>?[]}{-=_", " hello",
               "hello "
               "some more text to test out to see-if-long-texts-are allowed but only the printable ofcourse",
               " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~");

  INFO(text);
  REQUIRE(cgi::IsText(text));
}

TEST_CASE("Invalid IsText", "[cgi]")
{
  auto text = GENERATE(as<std::string_view>{}, "", "Hello\nWorld", "\t", "\n", "\nJohn Doe", "Test this string\t",
                       "Test this\tstring",
                       "try out this non-printable\x1b character"
                       "\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10\x11\x12\x13\x14\x15\x16"
                       "\x17\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f\x7f");

  INFO(text);
  REQUIRE_FALSE(cgi::IsText(text));
}

TEST_CASE("Valid IsParameter", "[cgi]")
{
  auto parameter = GENERATE(as<std::string_view>{}, "h=hello", "h= hello", "h=hello ", "h= hello ",
                            "hi=\"how=are=you=doing\""
                            "header=\"quoted-string\"",
                            "header= \"quo te d\t-string\"", "header=\" 'header=value ' \"");

  INFO(parameter);
  REQUIRE(cgi::IsParameter(parameter));
}

TEST_CASE("Valid IsParameter", "[cgi]")
{
  auto parameter = GENERATE(as<std::string_view>{}, "", "\n",
                            "\t"
                            "header",
                            "=value", "header =value", " header=value", "\"header\"=value", "\"header=\"value",
                            "\"header=value\"", "'header'=value", "hi=how=are=you=doing", "hi=h\"ow=are=you=doing\"");

  INFO(parameter);
  REQUIRE_FALSE(cgi::IsParameter(parameter));
}

TEST_CASE("Null byte checks", "[cgi]")
{
  FAIL("YASH!");
}
