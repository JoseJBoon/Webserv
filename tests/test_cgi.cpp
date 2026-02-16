/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_cgi.cpp                                       :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/10 14:55:36 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/15 21:27:36 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <filesystem>
#include <string>
#include <string_view>

#include "catch_amalgamated.hpp"
#include "cgi/CGI.hpp"
#include "cgi/CGIRequest.hpp"
#include "cgi/CGIResponse.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"

namespace FileSystem = std::filesystem;
using namespace cgi;

CGI SetupCGI(void)
{
  FileSystem::path cgi_bin{FileSystem::current_path() / "tests/cgi-bin"};

  CGI cgi{cgi_bin.c_str()};
  REQUIRE_FALSE(cgi.HasError());

  return cgi;
}

std::string CGIRequestEnvpToString(const CGIRequest& request)
{
  std::string buffer;
  buffer.reserve(1024);

  const auto& envp = request.GetEnvp();
  for (const auto& item : envp)
    buffer.append(item).append("\n");
  return buffer;
}

HTTPRequest CreateHTTPRequest(std::string_view message)
{
  HTTPParser parser;

  parser.Parse(message);
  const HTTPRequest& request = parser.GetRequest();
  if (parser.NeedsBodyDecision())
  {
    if (request.HasHeader("transfer-encoding"))
      parser.SetChunked();
    else if (request.GetContentLength())
      parser.SetContentLength(request.GetContentLength().value());
    else
      parser.SetNoBody();
    parser.Parse("");
  }

  REQUIRE(parser.ExitResult() == HTTPParser::ParseResult::Done);
  return request;
}

TEST_CASE("Initialize cgi", "[cgi]")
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

TEST_CASE("cgi request", "[cgi]")
{
  const FileSystem::path script{"cgi-bin/hello_world.sh"};
  constexpr std::string_view server_info{"127.0.0.1:8080"};
  constexpr std::string_view client_info{"127.0.0.2:9000"};

  SECTION("GET CGI request")
  {
    constexpr std::string_view client_message{
        "GET /cgi-bin/hello_world.sh HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "User-Agent: webserv/Catch2\r\n"
        "Connection: keep-alive\r\n"
        "Multi-Value-Header: value_a\r\n"
        "Multi-Value-Header: value_b\r\n"
        "Multi-Value-Header: value_c\r\n"
        "\r\n"};

    constexpr std::string_view cgi_request_sv{
        "GATEWAY_INTERFACE=CGI/1.1\n"
        "SCRIPT_NAME=hello_world.sh\n"
        "QUERY_STRING=\n"
        "REMOTE_ADDR=127.0.0.2\n"
        "REMOTE_HOST=127.0.0.2\n"
        "REQUEST_METHOD=GET\n"
        "SERVER_NAME=[127.0.0.1]\n"
        "SERVER_PORT=8080\n"
        "SERVER_PROTOCOL=HTTP/1.1\n"
        "SERVER_SOFTWARE=webserv/0.1\n"
        "HTTP_MULTI_VALUE_HEADER=value_a, value_b, value_c\n"
        "HTTP_USER_AGENT=webserv/Catch2\n"
        "HTTP_CONNECTION=keep-alive\n"};

    const HTTPRequest& http_request{CreateHTTPRequest(client_message)};
    CGIRequest cgi_request{http_request, script, server_info, client_info};

    REQUIRE(cgi_request.GetArgv().size() == 1);
    REQUIRE(cgi_request.GetArgv().at(0) == script.string());  // TODO: Argv[0] should be full path to script...

    REQUIRE(cgi_request.GetEnvp().size() == 13);
    REQUIRE(CGIRequestEnvpToString(cgi_request) == cgi_request_sv);

    REQUIRE(cgi_request.GetLeftover() == 0);
    REQUIRE(cgi_request.GetBody().empty());
  }

  SECTION("POST CGI request")
  {
    constexpr std::string_view client_message{
        "POST /cgi-bin/hello_world.sh HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "User-Agent: webserv/Catch2\r\n"
        "Connection: keep-alive\r\n"
        "Multi-Value-Header: value_a\r\n"
        "Multi-Value-Header: value_b\r\n"
        "Multi-Value-Header: value_c\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "d\r\n"
        "Hello, World!\r\n"
        "80\r\n"
        "Sed sit amet tortor ac augue ultrices mollis id quis nulla. Aliquam sit amet libero pellentesque, congue urna "
        "in, dapibus morbi.\r\n"
        "0\r\n"
        "\r\n"};

    constexpr std::string_view cgi_request_sv{
        "GATEWAY_INTERFACE=CGI/1.1\n"
        "SCRIPT_NAME=hello_world.sh\n"
        "QUERY_STRING=\n"
        "CONTENT_LENGTH=141\n"
        "CONTENT_TYPE=text/plain; charset=utf-8\n"
        "REMOTE_ADDR=127.0.0.2\n"
        "REMOTE_HOST=127.0.0.2\n"
        "REQUEST_METHOD=POST\n"
        "SERVER_NAME=[127.0.0.1]\n"
        "SERVER_PORT=8080\n"
        "SERVER_PROTOCOL=HTTP/1.1\n"
        "SERVER_SOFTWARE=webserv/0.1\n"
        "HTTP_TRANSFER_ENCODING=chunked\n"  // TODO: should this be filtered out?
        "HTTP_MULTI_VALUE_HEADER=value_a, value_b, value_c\n"
        "HTTP_USER_AGENT=webserv/Catch2\n"
        "HTTP_CONNECTION=keep-alive\n"};

    constexpr std::string_view cgi_body{
        "Hello, World!Sed sit amet tortor ac augue ultrices mollis id quis nulla. Aliquam sit amet libero "
        "pellentesque, congue urna "
        "in, dapibus morbi."};

    const HTTPRequest& http_request{CreateHTTPRequest(client_message)};
    CGIRequest cgi_request{http_request, script, server_info, client_info};

    REQUIRE(cgi_request.GetArgv().size() == 1);
    REQUIRE(cgi_request.GetArgv().at(0) == script.string());  // TODO: Argv[0] should be full path to script...

    REQUIRE(cgi_request.GetEnvp().size() == 16);
    REQUIRE(CGIRequestEnvpToString(cgi_request) == cgi_request_sv);

    REQUIRE(cgi_request.GetLeftover() == 141);
    REQUIRE(cgi_request.GetBody().length() == 141);
    REQUIRE(cgi_request.GetBody() == cgi_body);
  }

  SECTION("CGI Request with query string")
  {
    constexpr std::string_view client_message{
        "GET /cgi-bin/hello_world.sh?query=this&key=value&text=bla+bla+bla_bla HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "User-Agent: webserv/Catch2\r\n"
        "Connection: keep-alive\r\n"
        "Multi-Value-Header: value_a\r\n"
        "Multi-Value-Header: value_b\r\n"
        "Multi-Value-Header: value_c\r\n"
        "\r\n"};

    constexpr std::string_view cgi_request_sv{
        "GATEWAY_INTERFACE=CGI/1.1\n"
        "SCRIPT_NAME=hello_world.sh\n"
        "QUERY_STRING=query=this&key=value&text=bla+bla+bla_bla\n"
        "REMOTE_ADDR=127.0.0.2\n"
        "REMOTE_HOST=127.0.0.2\n"
        "REQUEST_METHOD=GET\n"
        "SERVER_NAME=[127.0.0.1]\n"
        "SERVER_PORT=8080\n"
        "SERVER_PROTOCOL=HTTP/1.1\n"
        "SERVER_SOFTWARE=webserv/0.1\n"
        "HTTP_MULTI_VALUE_HEADER=value_a, value_b, value_c\n"
        "HTTP_USER_AGENT=webserv/Catch2\n"
        "HTTP_CONNECTION=keep-alive\n"};

    const HTTPRequest& http_request{CreateHTTPRequest(client_message)};
    CGIRequest cgi_request{http_request, script, server_info, client_info};

    REQUIRE(cgi_request.GetArgv().size() == 1);
    REQUIRE(cgi_request.GetArgv().at(0) == script.string());  // TODO: Argv[0] should be full path to script...

    REQUIRE(cgi_request.GetEnvp().size() == 13);
    REQUIRE(CGIRequestEnvpToString(cgi_request) == cgi_request_sv);

    REQUIRE(cgi_request.GetLeftover() == 0);
    REQUIRE(cgi_request.GetBody().empty());
  }

  SECTION("CGI request with all components")
  {
    constexpr std::string_view client_message{
        "GET /cgi-bin/hello_world.sh?query=this&key=value&text=bla+bla+bla_bla HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "User-Agent: webserv/Catch2\r\n"
        "Connection: keep-alive\r\n"
        "Multi-Value-Header: value_a\r\n"
        "Transfer-Encoding: chunked\r\n"
        "Multi-Value-Header: value_b\r\n"
        "Multi-Value-Header: value_c\r\n"
        "\r\n"
        "1\r\n"
        "S\r\n"
        "64\r\n"
        "ed varius mauris ante, eget congue diam tincidunt non. Duis et justo eros. Sed ac elit non ipsum lao\r\n"
        "5\r\n"
        "reet \r\n"
        "6e\r\n"
        "placerat. Duis mattis, metus a elementum convallis, dui justo ultrices mauris, vitae malesuada nulla nunc non "
        "\r\n"
        "28\r\n"
        "ante. Nam lobortis, risus non tincidunt.\r\n"
        "0\r\n"
        "\r\n"};

    constexpr std::string_view cgi_request_sv{
        "GATEWAY_INTERFACE=CGI/1.1\n"
        "SCRIPT_NAME=hello_world.sh\n"
        "QUERY_STRING=query=this&key=value&text=bla+bla+bla_bla\n"
        "CONTENT_LENGTH=256\n"
        "CONTENT_TYPE=application/octet-stream\n"
        "REMOTE_ADDR=127.0.0.2\n"
        "REMOTE_HOST=127.0.0.2\n"
        "REQUEST_METHOD=GET\n"
        "SERVER_NAME=[127.0.0.1]\n"
        "SERVER_PORT=8080\n"
        "SERVER_PROTOCOL=HTTP/1.1\n"
        "SERVER_SOFTWARE=webserv/0.1\n"
        "HTTP_TRANSFER_ENCODING=chunked\n"  // TODO: should this be filtered out?
        "HTTP_MULTI_VALUE_HEADER=value_a, value_b, value_c\n"
        "HTTP_USER_AGENT=webserv/Catch2\n"
        "HTTP_CONNECTION=keep-alive\n"};

    constexpr std::string_view cgi_body{
        "Sed varius mauris ante, eget congue diam tincidunt non. Duis et justo eros. Sed ac elit non ipsum laoreet "
        "placerat. Duis mattis, metus a elementum convallis, dui justo ultrices mauris, vitae malesuada nulla nunc non "
        "ante. Nam lobortis, risus non tincidunt."};

    const HTTPRequest& http_request{CreateHTTPRequest(client_message)};
    CGIRequest cgi_request{http_request, script, server_info, client_info};

    REQUIRE(cgi_request.GetArgv().size() == 1);
    REQUIRE(cgi_request.GetArgv().at(0) == script.string());  // TODO: Argv[0] should be full path to script...

    REQUIRE(cgi_request.GetEnvp().size() == 16);
    REQUIRE(CGIRequestEnvpToString(cgi_request) == cgi_request_sv);

    REQUIRE(cgi_request.GetLeftover() == 256);
    REQUIRE(cgi_request.GetBody() == cgi_body);
  }
}

TEST_CASE("cgi response", "[cgi]")
{
  SECTION("document response (no status)")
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
    REQUIRE(headers.count("Content-Type") == 1);
    REQUIRE(headers.at("Content-Type") == "text/plain; charset=utf-8");
  }

  FAIL("document response with status");

  FAIL("Failed to create a proper response");
}

TEST_CASE("cgi process", "[cgi]")
{
  FAIL("Run a process!");
}
