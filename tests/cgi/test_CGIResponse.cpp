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
#include "cgi/CGIResponse.hpp"

using namespace cgi;
using CGIHeaders = std::unordered_map<std::string, std::string>;

TEST_CASE("cgi document response", "[cgi]")
{
  auto has_header_entry = [](const CGIHeaders& headers, const char* key, const char* value) -> bool
  {
    return headers.count(key) == 1 && headers.at(key) == value;
  };

  SECTION("Without Status")
  {
    constexpr std::string_view raw_response{
        "Content-Type: text/plain; charset=utf-8\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "X-CGI-Type: Some custom data here\n"
        "\n"
        "hello, world! What a beautiful day it is for some unit tests!"};

    constexpr std::string_view raw_body{raw_response.substr(119)};

    CGIResponse cgi_response{raw_response};

    REQUIRE(cgi_response.IsValid());
    REQUIRE(cgi_response.GetType() == CGIResponse::CGIResponseType::kDocumentResponse);
    REQUIRE(cgi_response.GetStatus().status_code == 200);
    REQUIRE(cgi_response.GetStatus().reason == "OK");
    REQUIRE(cgi_response.GetBody() == raw_body);

    const auto& headers = cgi_response.GetHeaders();
    REQUIRE(has_header_entry(headers, "Content-Type", "text/plain; charset=utf-8"));
    REQUIRE(has_header_entry(headers, "Server", "webserve/cgi"));
    REQUIRE(has_header_entry(headers, "Connection", "Keep-Alive"));
    REQUIRE(has_header_entry(headers, "X-CGI-Type", "Some custom data here"));
  }

  SECTION("With status")
  {
    constexpr std::string_view raw_response{
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 404 Page not found\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "X-CGI-Type: Some custom data here\n"
        "\n"
        "hello, world! What a beautiful day it is for some unit tests!"};

    constexpr std::string_view raw_body{raw_response.substr(146)};

    CGIResponse cgi_response{raw_response};

    REQUIRE(cgi_response.IsValid());
    REQUIRE(cgi_response.GetType() == CGIResponse::CGIResponseType::kDocumentResponse);
    REQUIRE(cgi_response.GetStatus().status_code == 404);
    REQUIRE(cgi_response.GetStatus().reason == "Page not found");
    REQUIRE(cgi_response.GetBody() == raw_body);

    const auto& headers = cgi_response.GetHeaders();
    REQUIRE(has_header_entry(headers, "Content-Type", "text/plain; charset=utf-8"));
    REQUIRE_FALSE(has_header_entry(headers, "Status", "404 Page not found"));
    REQUIRE(has_header_entry(headers, "Server", "webserve/cgi"));
    REQUIRE(has_header_entry(headers, "Connection", "Keep-Alive"));
    REQUIRE(has_header_entry(headers, "X-CGI-Type", "Some custom data here"));
  }

  SECTION("Status without reason")
  {
    constexpr std::string_view raw_response{
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 404\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "X-CGI-Type: Some custom data here\n"
        "\n"
        "hello, world! What a beautiful day it is for some unit tests!"};

    constexpr std::string_view raw_body{raw_response.substr(131)};

    CGIResponse cgi_response{raw_response};

    REQUIRE(cgi_response.IsValid());
    REQUIRE(cgi_response.GetType() == CGIResponse::CGIResponseType::kDocumentResponse);
    REQUIRE(cgi_response.GetStatus().status_code == 404);
    REQUIRE(cgi_response.GetStatus().reason.empty());
    REQUIRE(cgi_response.GetBody() == raw_body);

    const auto& headers = cgi_response.GetHeaders();
    REQUIRE(has_header_entry(headers, "Content-Type", "text/plain; charset=utf-8"));
    REQUIRE_FALSE(has_header_entry(headers, "Status", "404 Page not found"));
    REQUIRE(has_header_entry(headers, "Server", "webserve/cgi"));
    REQUIRE(has_header_entry(headers, "Connection", "Keep-Alive"));
    REQUIRE(has_header_entry(headers, "X-CGI-Type", "Some custom data here"));
  }

  SECTION("Valid but weirdly formatted")
  {
    constexpr std::string_view raw_response{
        "Content-Type:\ttext/plain;     \t   charset=utf-8\t\t\n"
        "Status:  302 Redirect Me                 \n"
        "server: \t   webserve/cgi\n"
        "Connection: Keep-Alive  \n"
        "X-CGI-type:   Some custom data here \t\t\t\t\n"
        "\n"};

    CGIResponse cgi_response{raw_response};

    REQUIRE(cgi_response.IsValid());
    REQUIRE(cgi_response.GetType() == CGIResponse::CGIResponseType::kDocumentResponse);
    REQUIRE(cgi_response.GetStatus().status_code == 302);
    REQUIRE(cgi_response.GetStatus().reason == "Redirect Me");
    REQUIRE(cgi_response.GetBody().empty());

    const auto& headers = cgi_response.GetHeaders();
    REQUIRE(has_header_entry(headers, "Content-Type", "text/plain;     \t   charset=utf-8"));
    REQUIRE_FALSE(has_header_entry(headers, "Status", "302 Redirect Me"));
    REQUIRE(has_header_entry(headers, "server", "webserve/cgi"));
    REQUIRE(has_header_entry(headers, "Connection", "Keep-Alive"));
    REQUIRE(has_header_entry(headers, "X-CGI-type", "Some custom data here"));
  }
}

TEST_CASE("cgi empty raw response", "[cgi]")
{
  auto raw_response =
      GENERATE(as<std::string_view>{}, "", "\n", "\n\n  \n                \n", " ", "                            ");
  CGIResponse cgi_response{raw_response};

  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetType() == CGIResponse::CGIResponseType::kInvalidResponse);
}

TEST_CASE("Status header field checks", "[cgi]")
{
  std::string_view raw_response;
  bool is_valid = true;

  SECTION("Status mispelled")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Stetus: 404 Page not found\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status lowercase")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "status: 404 Page not found\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status uppercase")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "STATUS: 404 Page not found\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status not followed after Content-Type")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Server: webserve/cgi\n"
        "Status: 404 Page not found\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
    is_valid = false;
  }

  CGIResponse cgi_response{raw_response};

  CAPTURE(cgi_response.IsValid(), raw_response);
  REQUIRE(cgi_response.IsValid() == is_valid);
  REQUIRE_FALSE(cgi_response.GetStatus().status_code == 404);
  REQUIRE_FALSE(cgi_response.GetStatus().reason == "Page not found");
}

TEST_CASE("Document Response ill formed", "[cgi]")
{
  std::string_view raw_response{};

  SECTION("lower-case content-type")
  {
    raw_response =
        "content-type: text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("t no capitilized")
  {
    raw_response =
        "Content-type: text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Content-Type misspelled")
  {
    raw_response =
        "C0ntent-type: text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Content- header")
  {
    raw_response =
        "Content-: text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("leading whitespace in header")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "   Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("trailing whitespace in header")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "Server   : webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("no newlines as seperators")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8 Status: 200 KO Server   : webserve/cgi SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status with no digits")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: xxx KO\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status missing digits")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: KO\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status 1 digit")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 3 KO\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status 2 digits")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 30 KO\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status with invalid code")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 30x KO\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status non printable in reason")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 400 B\ad Reqr\x06ue\ast\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Status as third header")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Server: webserve/cgi\n"
        "Status: 300 KO\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("missing : in header")
  {
    raw_response =
        "Content-type text/plain; charset=utf-8\n"
        "Status: 200 KO\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("missing newline seperator for header")
  {
    raw_response =
        "Content-type text/plain; charset=utf-8\n"
        "Status: 200 KO"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("no Content-Type header")
  {
    raw_response =
        "Status: 200 KO\n\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Content-Type after Status")
  {
    raw_response =
        "Status: 200 KO\n"
        "Content-type text/plain; charset=utf-8\n"
        "Server: webserve/cgi\n"
        "\n"
        "SOMEBODY ONCE TOLD ME ...";
  }

  SECTION("Duplicate Content-Type")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "Content-Type: text/plain; charset=utf-8\n"
        "X-CGI-Type: Some custom data here\n"
        "\n";
  }

  SECTION("Duplicate Status")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 200 OK\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "Status: 200 KO\n"
        "X-CGI-Type: Some custom data here\n"
        "\n";
  }

  SECTION("Duplicate Location")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 200 OK\n"
        "Server: webserve/cgi\n"
        "Location: http://localhost\n"
        "Connection: Keep-Alive\n"
        "X-CGI-Type: Some custom data here\n"
        "Location: http://localhost\n"
        "\n";
  }

  SECTION("missing new line seperator")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 400 Bad Request\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "X-CGI-Type: Some custom data here\n";
  }

  SECTION("leading space before newline seperator")
  {
    raw_response =
        "Content-Type: text/plain; charset=utf-8\n"
        "Status: 400 Bad Request\n"
        "Server: webserve/cgi\n"
        "Connection: Keep-Alive\n"
        "X-CGI-Type: Some custom data here\n"
        " \n";
  }

  CGIResponse cgi_response{raw_response};

  INFO(raw_response);
  REQUIRE_FALSE(cgi_response.IsValid());
  REQUIRE(cgi_response.GetType() == CGIResponse::CGIResponseType::kInvalidResponse);
  REQUIRE(cgi_response.GetBody().empty());
}

TEST_CASE("Local Redirect Response", "[cgi][!mayfail]")
{
  FAIL("Not implemented!");
}

TEST_CASE("Client Redirect Response", "[cgi][!mayfail]")
{
  FAIL("Not implemented!");
}

TEST_CASE("Client Redirect Response with Document", "[cgi][!mayfail]")
{
  FAIL("Not implemented!");
}
