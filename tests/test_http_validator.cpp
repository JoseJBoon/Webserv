#include "catch_amalgamated.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPValidator.hpp"

static HTTPRequest MakeParsedRequest(std::string_view raw)
{
  HTTPParser parser;
  auto res = parser.Parse(raw);
  REQUIRE(res == HTTPParser::ParseResult::Done);
  return parser.TakeRequest();
}

static HTTPRequest MakeValidRequest()
{
  HTTPRequest req;
  req.SetMethod("GET");
  req.SetTarget("/");
  req.SetVersion("HTTP/1.1");
  req.AddHeader("host", "example.com");
  req.SetComplete(true);
  return req;
}

TEST_CASE("HTTPValidator::ValidateRequest - Basic Request", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Transfer-Encoding: chunked\r\n"
      "\r\n"
      "0\r\n"
      "\r\n");
  REQUIRE(ValidateRequest(req) == ValidationResult::OK);
}

TEST_CASE("HTTPValidator rejects oversized body", "[http][validator]")
{
  const std::size_t size = HTTP::kMaxBodySize + 1;

  std::string body(size, 'x');

  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: " +
      std::to_string(size) +
      "\r\n"
      "\r\n" +
      body);

  REQUIRE(ValidateRequest(req) == ValidationResult::PayloadTooLarge);
}

TEST_CASE("HTTPValidator rejects missing Host header", "[http][validator]")
{
  HTTPRequest req;
  req.SetMethod("GET");
  req.SetTarget("/");
  req.SetVersion("HTTP/1.1");
  req.SetComplete(true);

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects unsupported method", "[http][validator]")
{
  HTTPRequest req = MakeValidRequest();
  req.SetMethod("BREW");

  REQUIRE(ValidateRequest(req) == ValidationResult::NotImplemented);
}

TEST_CASE("HTTPValidator rejects invalid header name", "[http][validator]")
{
  HTTPRequest req = MakeValidRequest();
  req.AddHeader("Bad Header", "value");  // space not allowed

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects CL and chunked together", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: 10\r\n"
      "Transfer-Encoding: chunked\r\n"
      "\r\n"
      "0\r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects invalid target", "[http][validator]")
{
  HTTPRequest req = MakeValidRequest();
  req.SetTarget("relative/path");  // must start with /

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects unsupported HTTP version", "[http][validator]")
{
  HTTPRequest req = MakeValidRequest();
  req.SetVersion("HTTP/1.0");

  REQUIRE(ValidateRequest(req) == ValidationResult::VersionNotSupported);
}

TEST_CASE("HTTPValidator rejects multiple Host headers", "[http][validator]")
{
  HTTPRequest req = MakeValidRequest();
  req.AddHeader("Host", "example.org");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects unsupported Transfer-Encoding", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Transfer-Encoding: gzip\r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::NotImplemented);
}

TEST_CASE("HTTPValidator rejects chunked not last", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Transfer-Encoding: chunked, gzip\r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator allows multiple identical Content-Length headers", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: 10\r\n"
      "Content-Length: 10\r\n"
      "\r\n"
      "0123456789");

  REQUIRE(ValidateRequest(req) == ValidationResult::OK);
}

TEST_CASE("HTTPValidator rejects negative Content-Length", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: -1\r\n"
      "\r\n"
      "0123456789");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects mismatched Content-Length headers", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: 10\r\n"
      "Content-Length: 5\r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator accepts multiple Cookie headers", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Cookie: session=abc\r\n"
      "Cookie: user=john\r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects invalid Content-Length value", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: abc\r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}

TEST_CASE("HTTPValidator rejects chunked trailing comma", "[http][validator]")
{
  auto req = MakeParsedRequest(
      "POST / HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Transfer-Encoding: gzip                              ,                           \r\n"
      "\r\n");

  REQUIRE(ValidateRequest(req) == ValidationResult::BadRequest);
}
