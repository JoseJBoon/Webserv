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

TEST_CASE("CGI document response without status field", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Server: webserve/cgi\n"
      "Connection: Keep-Alive\n"
      "X-CGI-Type: Some custom data here\n"
      "\n"
      "hello, world! What a beautiful day it is for some unit tests!"};

  std::string_view raw_body{"hello, world! What a beautiful day it is for some unit tests!"};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE(cgi_response->GetStatus().status_code == 200);
  REQUIRE(cgi_response->GetStatus().reason == "OK");
  REQUIRE(cgi_response->GetBody() == raw_body);

  const auto& headers = cgi_response->GetHeaders();
  REQUIRE(HasHeaderEntry(headers, "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(headers.count("Status") == 0);
  REQUIRE(HasHeaderEntry(headers, "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(headers, "Connection", "Keep-Alive"));
  REQUIRE(HasHeaderEntry(headers, "X-CGI-Type", "Some custom data here"));
}

TEST_CASE("CGI document response with status field", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 404 Page not found\n"
      "Server: webserve/cgi\n"
      "Connection: Keep-Alive\n"
      "X-CGI-Type: Some custom data here\n"
      "\n"
      "hello, world! What a beautiful day it is for some unit tests!"};

  std::string_view raw_body{"hello, world! What a beautiful day it is for some unit tests!"};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE(cgi_response->GetStatus().status_code == 404);
  REQUIRE(cgi_response->GetStatus().reason == "Page not found");
  REQUIRE(cgi_response->GetBody() == raw_body);

  const auto& headers = cgi_response->GetHeaders();
  REQUIRE(HasHeaderEntry(headers, "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(headers.count("Status") == 0);
  REQUIRE(HasHeaderEntry(headers, "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(headers, "Connection", "Keep-Alive"));
  REQUIRE(HasHeaderEntry(headers, "X-CGI-Type", "Some custom data here"));
}

TEST_CASE("CGI document response with status (code, no reason) field", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 403\n"
      "Server: webserve/cgi\n"
      "Connection: Keep-Alive\n"
      "X-CGI-Type: Some custom data here\n"
      "\n"
      "hello, world! What a beautiful day it is for some unit tests!"};

  std::string_view raw_body{"hello, world! What a beautiful day it is for some unit tests!"};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE(cgi_response->GetStatus().status_code == 403);
  REQUIRE(cgi_response->GetStatus().reason == "");
  REQUIRE(cgi_response->GetBody() == raw_body);

  const auto& headers = cgi_response->GetHeaders();
  REQUIRE(HasHeaderEntry(headers, "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(headers.count("Status") == 0);
  REQUIRE(HasHeaderEntry(headers, "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(headers, "Connection", "Keep-Alive"));
  REQUIRE(HasHeaderEntry(headers, "X-CGI-Type", "Some custom data here"));
}

TEST_CASE("CGI document response weirdly formatted", "[cgi]")
{
  std::string_view raw_response{
      "Server: \t   webserve/cgi\n"
      "Status:  302 Redirect Me                 \n"
      "Connection: Keep-Alive  \n"
      "Content-Type:\ttext/plain;     \t   charset=utf-8\t\t\n"
      "X-CGI-Type:   Some custom data here \t\t\t\t\n"
      "\n"};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE(cgi_response->GetStatus().status_code == 302);
  REQUIRE(cgi_response->GetStatus().reason == "Redirect Me");
  REQUIRE(cgi_response->GetBody() == "");

  const auto& headers = cgi_response->GetHeaders();
  REQUIRE(HasHeaderEntry(headers, "Content-Type", "text/plain;     \t   charset=utf-8"));
  REQUIRE(headers.count("Status") == 0);
  REQUIRE(HasHeaderEntry(headers, "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(headers, "Connection", "Keep-Alive"));
  REQUIRE(HasHeaderEntry(headers, "X-CGI-Type", "Some custom data here"));
}

TEST_CASE("cgi response with multi value", "[cgi]")
{
  auto has_header_entry = [](const CGIHeaders& headers, const char* key, const char* value) -> bool
  {
    return headers.count(key) == 1 && headers.at(key) == value;
  };

  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Server: webserve/cgi\n"
      "Connection: Keep-Alive\n"
      "Server: webserve/cgi\n"
      "X-CGI-Type: Some custom data here\n"
      "\n"
      "hello, world! What a beautiful day it is for some unit tests!"};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE(cgi_response->GetStatus().status_code == 200);
  REQUIRE(cgi_response->GetStatus().reason == "OK");
  REQUIRE(cgi_response->GetBody() == "hello, world! What a beautiful day it is for some unit tests!");

  const auto& headers = cgi_response->GetHeaders();
  REQUIRE(has_header_entry(headers, "Server", "webserve/cgi, webserve/cgi"));
}

TEST_CASE("cgi empty raw response", "[cgi]")
{
  auto raw_response =
      GENERATE(as<std::string_view>{}, "", "\n", "\n\n  \n                \n", " ", "                            ");

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
}

TEST_CASE("Status header mispelled", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Stetus: 404 Page not found\n"
      "Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE_FALSE(cgi_response->GetStatus().status_code == 404);
  REQUIRE_FALSE(cgi_response->GetStatus().reason == "Page not found");
}

TEST_CASE("Status header lowercase", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "status: 404 Page not found\n"
      "Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  auto cgi_response = CGIParser::Parse(raw_response);
  REQUIRE(cgi_response.has_value());
  REQUIRE_FALSE(cgi_response->GetStatus().status_code == 404);
  REQUIRE_FALSE(cgi_response->GetStatus().reason == "Page not found");
}

TEST_CASE("Status header uppercase", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "STATUS: 404 Page not found\n"
      "Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(cgi_response.IsValid(), raw_response);
  REQUIRE(cgi_response.IsValid() == true);
  REQUIRE_FALSE(cgi_response.GetStatus().status_code == 404);
  REQUIRE_FALSE(cgi_response.GetStatus().reason == "Page not found");
}

TEST_CASE("Status header as final header field", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Server: webserve/cgi\n"
      "Status: 404 Page not found\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(cgi_response.IsValid(), raw_response);
  REQUIRE(cgi_response.IsValid() == true);
  REQUIRE(cgi_response.GetStatus().status_code == 404);
  REQUIRE(cgi_response.GetStatus().reason == "Page not found");
}

TEST_CASE("Status header as first header field", "[cgi]")
{
  std::string_view raw_response{
      "Status: 404 Page not found\n"
      "Content-Type: text/plain; charset=utf-8\n"
      "Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(cgi_response.IsValid(), raw_response);
  REQUIRE(cgi_response.IsValid() == true);
  REQUIRE(cgi_response.GetStatus().status_code == 404);
  REQUIRE(cgi_response.GetStatus().reason == "Page not found");
}

TEST_CASE("Document Response ill formed - Lowercase content-type", "[cgi]")
{
  std::string_view raw_response{
      "content-type: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE_FALSE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - Content-[t]ype", "[cgi]")
{
  std::string_view raw_response{
      "Content-type: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE_FALSE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - Content-Type misspelled", "[cgi]")
{
  std::string_view raw_response{
      "C0ntent-type: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE_FALSE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
}

TEST_CASE("Document Response ill formed - Content-[type]:", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE_FALSE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
}

TEST_CASE("Document Response ill formed - Leading whitespace at header", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "   Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Trailing whitespace at header", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "Server   : webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - No newline between headers", "[cgi]")
{
  std::string_view raw_response{
      "Server: webserve/cgi "
      "Content-Type: text/plain; charset=utf-8 "
      "Status: 204 KO"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE_FALSE(cgi_response.GetStatus().status_code == 204);
  REQUIRE_FALSE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Status with no digits", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: xxx KO\n"
      "Server   : webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Missing digits for status", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Single digit for status", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: 4 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - double digit for status", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: 40 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - quad digits for status", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: 4044 KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - Status without separator", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: 404KO\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - Status with non-printables", "[cgi]")
{
  std::string_view raw_response{
      "Content-: text/plain; charset=utf-8\n"
      "Status: 400 B\ad Reqr\x06ue\ast\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
}

TEST_CASE("Document Response ill formed - No header-value separator", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 200 KO\n"
      "Server webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Missing newline separator", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8"
      "Status: 204 KO\n"
      "Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE_FALSE(cgi_response.GetStatus().status_code == 204);
  REQUIRE_FALSE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - No Content-Type or Location header", "[cgi]")
{
  std::string_view raw_response{
      "Status: 201 KO\n"
      "Server: webserve/cgi\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE_FALSE(cgi_response.GetBody().empty());
  REQUIRE_FALSE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(cgi_response.GetStatus().status_code == 201);
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Duplicate Content-Type", "[cgi]")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 201 KO\n"
      "Server: webserve/cgi\n"
      "Content-Type: text/plain; charset=utf-8\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(cgi_response.GetStatus().status_code == 201);
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Duplicate Status", "[cgi]")
{
  std::string_view raw_response{
      "Status: 201 KO\n"
      "Server: webserve/cgi\n"
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 404 Page not found\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(cgi_response.GetStatus().status_code == 201);
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Duplicate Location", "[cgi]")
{
  std::string_view raw_response{
      "Status: 201 KO\n"
      "Location: /index.html\n"
      "Server: webserve/cgi\n"
      "Content-Type: text/plain; charset=utf-8\n"
      "Location: http://localhost\n"
      "\n"
      "SOMEBODY ONCE TOLD ME ..."};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Location", "/index.html"));
  REQUIRE(cgi_response.GetStatus().status_code == 201);
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Missing ending newline", "[cgi]")
{
  std::string_view raw_response{
      "Status: 201 KO\n"
      "Location: /index.html\n"
      "Server: webserve/cgi\n"
      "Content-Type: text/plain; charset=utf-8\n"};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Location", "/index.html"));
  REQUIRE(cgi_response.GetStatus().status_code == 201);
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response ill formed - Ending newline is not empty", "[cgi]")
{
  std::string_view raw_response{
      "Status: 201 KO\n"
      "Location: /index.html\n"
      "Server: webserve/cgi\n"
      "Content-Type: text/plain; charset=utf-8\n"
      " \n"};

  CGIResponse cgi_response{raw_response};

  CAPTURE(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Server", "webserve/cgi"));
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Location", "/index.html"));
  REQUIRE(cgi_response.GetStatus().status_code == 201);
  REQUIRE(cgi_response.GetStatus().reason == "KO");
}

TEST_CASE("Document Response with empty body")
{
  std::string_view raw_response{
      "Content-Type: text/plain; charset=utf-8\n"
      "Status: 202 Awesome\n"
      "\n"};

  CGIResponse cgi_response{raw_response};
  REQUIRE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Content-Type", "text/plain; charset=utf-8"));
  REQUIRE(cgi_response.GetStatus().status_code == 202);
  REQUIRE(cgi_response.GetStatus().reason == "Awesome");
}

TEST_CASE("Document Response with relative Location")
{
  std::string_view raw_response{
      "Location: /index.html\n"
      "\n"};

  CGIResponse cgi_response{raw_response};
  REQUIRE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Location", "/index.html"));
  REQUIRE(cgi_response.GetStatus().status_code == 302);
  REQUIRE(cgi_response.GetStatus().reason == "Found");
  REQUIRE(cgi_response.IsLocalRedirect());
  REQUIRE(cgi_response.LocalTarget() == "/index.html");
}

TEST_CASE("Document Response with absolute-uri Location")
{
  std::string_view raw_response{
      "Location: https://google.com\n"
      "\n"};

  CGIResponse cgi_response{raw_response};
  REQUIRE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetBody().empty());
  REQUIRE(HasHeaderEntry(cgi_response.GetHeaders(), "Location", "https://google.com"));
  REQUIRE(cgi_response.GetStatus().status_code == 302);
  REQUIRE(cgi_response.GetStatus().reason == "Found");
  REQUIRE_FALSE(cgi_response.IsLocalRedirect());
}
