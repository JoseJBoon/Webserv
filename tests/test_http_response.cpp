#include <string>
#include <string_view>

#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPUtils.hpp"
#include "Server.hpp"

TEST_CASE("DispatchRequest - GET returns 200 and correct Content-Length", "[dispatch]")
{
  HTTPRequest req;
  req.SetMethod("GET");
  req.SetTarget("/");  // or SetPath if you have it
  req.SetVersion("HTTP/1.1");
  req.SetHeader("Host", "example.com");

  Server s;  // or whatever holds DispatchRequestForTest
  HTTPResponse resp = s.DispatchRequest(req);

  REQUIRE(resp.GetStatusCode() == 200);

  std::string wire = HTTP::wire::SerializeResponse(resp);

  // Must contain status line
  REQUIRE(wire.find("HTTP/1.1 200") != std::string::npos);

  // Body is whatever you decided
  const std::string body = resp.GetBody();
  REQUIRE(wire.rfind(body) != std::string::npos);

  // Content-Length must match body size
  const std::string cl = "Content-Length: " + std::to_string(body.size()) + "\r\n";
  REQUIRE(wire.find(cl) != std::string::npos);
}
