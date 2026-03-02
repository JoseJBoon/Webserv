/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_CGIParsingRules.cpp                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/24 17:21:57 by jboon         #+#    #+#                 */
/*   Updated: 2026/03/02 09:43:37 by jboon         ########   odam.nl         */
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

TEST_CASE("Invalid IsParameter", "[cgi]")
{
  auto parameter =
      GENERATE(as<std::string_view>{}, "", "\n",
               "\t"
               "header",
               "=value", "header =value", " header=value", "\"header\"=value", "\"header=\"value", "\"header=value\"",
               "'header'=value", "hi=how=are=you=doing", "hi=h\"ow=are=you=doing\"", "header=v\alue");

  INFO(parameter);
  REQUIRE_FALSE(cgi::IsParameter(parameter));
}

TEST_CASE("Null byte checks", "[cgi]")
{
  std::string s;
  s.resize(20);

  REQUIRE_FALSE(cgi::IsText(s));
  REQUIRE_FALSE(cgi::IsToken(s));
  REQUIRE_FALSE(cgi::IsQuotedString(s));
  REQUIRE_FALSE(cgi::IsParameter(s));

  s = "Hello, World!";
  s.insert(s.begin() + 3, '\0');
  REQUIRE_FALSE(cgi::IsText(s));
  REQUIRE_FALSE(cgi::IsToken(s));
  REQUIRE_FALSE(cgi::IsQuotedString(s));
  REQUIRE_FALSE(cgi::IsParameter(s));

  s = "header=value";
  s.insert(s.find_first_of('=', 0), '\0');
  REQUIRE_FALSE(cgi::IsParameter(s));

  s = "header=value";
  s.insert(s.find_first_of('=', 0) + 1, '\0');
  REQUIRE_FALSE(cgi::IsParameter(s));

  s = "\"\"";
  s.insert(s.find_first_of('\"', 0) + 1, '\0');
  REQUIRE_FALSE(cgi::IsQuotedString(s));

  s = "\"Some text inside here\"";
  s.insert(s.begin() + 8, '\0');
  REQUIRE_FALSE(cgi::IsQuotedString(s));
}

TEST_CASE("Valid MediaType", "[cgi]")
{
  auto media_type =
      GENERATE(as<std::string>{}, "application/json", "application/ld+json", "application/msword", "application/pdf",
               "application/sql", "application/vnd.api+json", "application/vnd.microsoft.portable-executable",
               "application/vnd.ms-excel", "application/vnd.ms-powerpoint", "application/vnd.oasis.opendocument.text",
               "application/vnd.openxmlformats-officedocument.presentationml.presentation",
               "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet",
               "application/vnd.openxmlformats-officedocument.wordprocessingml.document",
               "application/x-www-form-urlencoded", "application/xml", "application/zip", "application/zstd",
               "audio/mpeg", "audio/ogg", "image/avif", "image/jpeg", "image/png", "image/svg+xml", "image/tiff",
               "model/obj", "multipart/form-data", "text/plain", "text/css", "text/csv", "text/html", "text/javascrip",
               "text/xml", "video/x-ms-wm", "x-conference/x-cooltalk", "application/vnd.fujitsu.oasys3");
  auto parameter = GENERATE(
      as<std::string_view>{}, "", ";charset=us-ascii", ";charset=UTF-8", ";charset=iso-8859-x",
      ";name=\"myFile\"; filename=\"img.jpg\"", "; boundary=---------------------------8721656041911415653955004498",
      "; header=value; header=value; header=value; header=value; header=value",
      ";header=value;header=value;header=value", ";\t\theader=value; header=value\t;header=value   ");
  media_type.append(parameter);

  INFO(media_type);
  REQUIRE(cgi::IsMediaType(media_type));
}

TEST_CASE("Invalid MediaType", "[cgi]")
{
  auto media_type = GENERATE(
      as<std::string>{}, "application/ json", "application /ld+json", "application/msword/msword",
      "application/pdf application/pdf", "applic\ation/sql", "application vnd.api+json",
      "applicationvnd.microsoft.portable-executable", "application/vnd.(ms-excel)", "application/\tvnd.ms-powerpoint",
      "application\t/vnd.oasis.opendocument.text", "application\t/\tvnd.openxml", "/plain", "text/", "plain", "text");
  auto parameter = GENERATE(
      as<std::string_view>{}, "", ";charset=us-ascii", ";charset=UTF-8", ";charset=iso-8859-x",
      ";name=\"myFile\"; filename=\"img.jpg\"", "; boundary=---------------------------8721656041911415653955004498",
      "; header=value; header=value; header=value; header=value; header=value",
      ";header=value;header=value;header=value", ";\t\theader=value; header=value\t;header=value   ");
  media_type.append(parameter);

  INFO(media_type);
  REQUIRE_FALSE(cgi::IsMediaType(media_type));
}
