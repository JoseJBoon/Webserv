/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_CGIParser.cpp                                 :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/24 17:21:57 by jboon         #+#    #+#                 */
/*   Updated: 2026/03/17 00:26:53 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <string>
#include <string_view>

#include "catch_amalgamated.hpp"
#include "cgi/CGIParser.hpp"

TEST_CASE("Valid IsToken", "[cgi]")
{
  auto token = GENERATE(as<std::string_view>{},
                        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                        "1234567890!#$%&'*+-.`^_{|}~",
                        "a", "token.without.spaces");

  CAPTURE(token);
  REQUIRE(cgi::CGIParser::IsToken(token));
}

TEST_CASE("Invalid IsToken", "[cgi]")
{
  auto token =
      GENERATE(as<std::string_view>{}, "", " ", "          ", "\n", "a\x02hello", "token with spaces", "token         ",
               "token ", "         token", " token", "\a\a\a\a\a\a\atoken", "token\x06\x06\x06\x06", "token\ntoken",
               "token\ttoken", "token token", "token?token", "token=token");

  CAPTURE(token);
  REQUIRE_FALSE(cgi::CGIParser::IsToken(token));
}

TEST_CASE("Valid IsQuotedString", "[cgi]")
{
  auto quoted_string = GENERATE(as<std::string_view>{}, "\"\"", "\"hello world\"", "\"\t\"", "\" \"", "\"''\"",
                                "\"             \"", "\"\t\t\t\"", "\"HelloWorld\"");

  CAPTURE(quoted_string);
  REQUIRE(cgi::CGIParser::IsQuotedString(quoted_string));
}

TEST_CASE("Invalid IsQuotedString", "[cgi]")
{
  auto quoted_string =
      GENERATE(as<std::string_view>{}, "", "hello, world", "\"hello world", "hello world\"", "\"", "\"\"\"", "\"\"\"\"",
               "\"hello\nworld\"", "\"'\n'\"", "\"\a\ahello world\"", "\"hello\a\"", "''", "'Hello, World'",
               "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"", "\"\"\"\"\"\"\"\"\"\"", "Hello\aWorld");

  CAPTURE(quoted_string);
  REQUIRE_FALSE(cgi::CGIParser::IsQuotedString(quoted_string));
}

TEST_CASE("Valid IsText", "[cgi]")
{
  auto text =
      GENERATE(as<std::string_view>{}, "a", "hello world", " ", "'\"~,./<>?[]}{-=_", " hello",
               "hello "
               "some more text to test out to see-if-long-texts-are allowed but only the printable ofcourse",
               " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~");

  CAPTURE(text);
  REQUIRE(cgi::CGIParser::IsText(text));
}

TEST_CASE("Invalid IsText", "[cgi]")
{
  auto text = GENERATE(as<std::string_view>{}, "", "Hello\nWorld", "\t", "\n", "\nJohn Doe", "Test this string\t",
                       "Test this\tstring",
                       "try out this non-printable\x1b character"
                       "\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10\x11\x12\x13\x14\x15\x16"
                       "\x17\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f\x7f");

  CAPTURE(text);
  REQUIRE_FALSE(cgi::CGIParser::IsText(text));
}

TEST_CASE("Valid IsParameter", "[cgi]")
{
  auto parameter = GENERATE(as<std::string_view>{}, "h=hello", "hi=hello ", "hi=\"how=are=you=doing\"",
                            "header=\"quoted-string\"", "h=\" hello\"", "h=\"hello \"", "h=\" hello \"",
                            "header=\"quo te d\t-string\"", "header=\" 'header=value ' \"", "'header'=value");

  CAPTURE(parameter);
  REQUIRE(cgi::CGIParser::IsParameter(parameter));
}

TEST_CASE("Invalid IsParameter", "[cgi]")
{
  auto parameter = GENERATE(as<std::string_view>{}, "", "\n",
                            "\t"
                            "header",
                            "header= \"quo te d\t-string\"", "header= ", "a= hello", "b=hello a", "c= hello ", "=value",
                            "header =value", "\"header\"=value", "\"header=\"value", "\"header=value\"",
                            "hi=how=are=you=doing", "hi=h\"ow=are=you=doing\"", "header=v\alue");

  CAPTURE(parameter);
  REQUIRE_FALSE(cgi::CGIParser::IsParameter(parameter));
}

TEST_CASE("Null byte checks", "[cgi]")
{
  std::string s;
  s.resize(20);

  REQUIRE_FALSE(cgi::CGIParser::IsText(s));
  REQUIRE_FALSE(cgi::CGIParser::IsToken(s));
  REQUIRE_FALSE(cgi::CGIParser::IsQuotedString(s));
  REQUIRE_FALSE(cgi::CGIParser::IsParameter(s));

  s = "Hello, World!";
  s.insert(s.begin() + 3, '\0');
  REQUIRE_FALSE(cgi::CGIParser::IsText(s));
  REQUIRE_FALSE(cgi::CGIParser::IsToken(s));
  REQUIRE_FALSE(cgi::CGIParser::IsQuotedString(s));
  REQUIRE_FALSE(cgi::CGIParser::IsParameter(s));

  s = "header=value";
  s.insert(s.find_first_of('='), 1, '\0');
  REQUIRE_FALSE(cgi::CGIParser::IsParameter(s));

  s = "header=value";
  s.insert(s.find_first_of('=') + 1, 1, '\0');
  REQUIRE_FALSE(cgi::CGIParser::IsParameter(s));

  s = "\"\"";
  s.insert(s.find_first_of('\"') + 1, 1, '\0');
  REQUIRE_FALSE(cgi::CGIParser::IsQuotedString(s));

  s = "\"Some text inside here\"";
  s.insert(s.begin() + 8, '\0');
  REQUIRE_FALSE(cgi::CGIParser::IsQuotedString(s));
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
  auto parameter = GENERATE(as<std::string_view>{}, "", ";charset=us-ascii", ";charset=UTF-8", ";charset=iso-8859-x",
                            ";name=\"myFile\"; filename=\"img.jpg\"",
                            "; boundary=---------------------------8721656041911415653955004498",
                            "; header=value; header=value; header=value; header=value; header=value",
                            ";header=value;header=value;header=value",
                            ";\t\theader=value; header=value\t;header=value   ", ";\tcharset=utf-8");
  media_type.append(parameter);

  CAPTURE(media_type);
  REQUIRE(cgi::CGIParser::IsMediaType(media_type));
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

  CAPTURE(media_type);
  REQUIRE_FALSE(cgi::CGIParser::IsMediaType(media_type));
}

TEST_CASE("Invalid MediaType parameters", "[cgi]")
{
  auto media_type = GENERATE(as<std::string>{}, "text/plain", "application/json", "text/html", "image/png",
                             "application/vnd.ms-powerpoint");
  auto parameter = GENERATE(as<std::string_view>{}, ";", ";;", ";;;;;;;;;;", "; ", "; ; ", "; ; ; ;", ";charset=UTF-8;",
                            ";charset=UTF-8 ;", ";charset=UTF-8 ; ", ";charset=UTF-8;charset=UTF-8;", ";\"\"",
                            ";\"charset=UTF-8\"", ";a;b;c", ";;charset=UTF-8", ";charset=UTF-8;;",
                            ";header=", ";=value", ";header=;value", "header;=;value", " charset=UTF-8");
  media_type.append(parameter);

  CAPTURE(media_type);
  REQUIRE_FALSE(cgi::CGIParser::IsMediaType(media_type));
}

TEST_CASE("Valid IsFieldContent", "[cgi]")
{
  auto field_content = GENERATE(
      as<std::string_view>{}, "", " ", "\t", " \t", "a", "adf045ias", "hello world!", "hello\tTab!", "\",\"",
      "40i.Q*Ku9+'2dO|0$ljp", "sPP#NYiP!0QC}{*A+Jb8mt$C1p\t\t\t\t\tkdYt9}FYKY+|jkWMuwh#zb4\t",
      "\"sP]PNY/iP0?QC](*A[Jb.mt$C1pkd^Yt9}FYKY+]jkWMuwh#zb4\"", "\"\"", "\"\"\"\"", "\"value\"\"value\"",
      "\"value\" token \"value\"", "token \"value\" token \"value\"", "token \"value\" token \"value\" token",
      "\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"\"", "'' ", "!#$%&'*+-.`^_{|}~", "\"?\"", "'', ", "','", ")(", ">", "<",
      "?", "   \t token    token \"quote\"\"quote\" \"quote\" token\"quote\"token\"quote\"   \t token \"quote\"",
      "t45AYzA4}S{F}-{quGd\\");

  CAPTURE(field_content);
  REQUIRE(cgi::CGIParser::IsFieldContent(field_content));
}

TEST_CASE("Invalid IsFieldContent", "[cgi]")
{
  auto field_content =
      GENERATE(as<std::string_view>{}, "\x1", "\x3", "\x7", "\x19", "Hello, \a!", "t45AYzA4}S{F}-{quGd\\\x11",
               "hello,\x7Fworld!", "sP]PNY/iP0?QC](*A[Jb\x7mt$C1pkdYt9}FYKY+]jkWMuwh#zb4", "\"", "\"\"\"",
               "\"value\"value\"token", "40i.Q*Ku9+'2dO|0£ljp",
               "   \t token    token \"quote\"\"quote\" \"quote\" token\"quote\"token\"quote\"  \a\t token \"quote\"");

  CAPTURE(field_content);
  REQUIRE_FALSE(cgi::CGIParser::IsFieldContent(field_content));
}

TEST_CASE("Valid IsLocation", "[cgi]")
{
  auto location = GENERATE(as<std::string_view>{}, "http://hello.world.com", "https://google.com",
                           "https://www.google.com", "https://hello-world.com?key=value&key1=value1", "/", "/path",
                           "https://%20%20google.com", "https://google%20google.com", "https://google%FFgoogle.com",
                           "https://google%00google.com", "https://google%00google.com", "https://localhost",
                           "https://local%1A%1A%1A%1A%1A%1A%1Ahost", "https://local%1A333host", "/path/to/file.txt",
                           "/./current", "/../parent", "/some-path/path*path/", "/index.html", "/%20");

  CAPTURE(location);
  REQUIRE(cgi::CGIParser::IsLocation(location));
}

TEST_CASE("Invalid IsLocation", "[cgi]")
{
  auto location =
      GENERATE(as<std::string_view>{}, "https://", "http://", "https:/", "http:/", "http:/hello.world.com",
               "https:/google.com", "://", "ftp://", "https:/\a/", "\ahttps://", "https://\a", "http:/\a/", "\ahttp://",
               "http://\a", "%20", "https://%2localhost", "http://local%", "http://localhost%20%2",
               "https://localhost%7xF", "/\a/index.html", "./current/index.html", ".", "..", "fdsa", ",/");

  CAPTURE(location);
  REQUIRE_FALSE(cgi::CGIParser::IsLocation(location));
}
