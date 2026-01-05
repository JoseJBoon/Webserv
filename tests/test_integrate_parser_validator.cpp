#include "catch_amalgamated.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPValidator.hpp"

struct ParsedAndValidated
{
    HTTPParser::ParseResult parse;
    std::optional<ValidationResult> validate;
};

static ParsedAndValidated ParseAndValidate(std::string_view raw)
{
    HTTPParser parser;
    auto pres = parser.Parse(raw);

    if (pres != HTTPParser::ParseResult::Done)
        return { pres, std::nullopt };

    HTTPRequest req = parser.TakeRequest();
    return { pres, ValidateRequest(req) };
}


TEST_CASE("Parser + Validator: valid chunked request", "[http][integration]")
{
    auto res = ParseAndValidate(
        "POST / HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "0\r\n"
        "\r\n"
    );

    REQUIRE(res.parse == HTTPParser::ParseResult::Done);
    REQUIRE(res.validate == ValidationResult::OK);
}


TEST_CASE("Parser + Validator: invalid HTTP version", "[http][integration]")
{
    auto res = ParseAndValidate(
        "POST / HTTP/1.0\r\n"
        "Host: example.com\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "0\r\n"
        "\r\n"
    );

    REQUIRE(res.parse == HTTPParser::ParseResult::Error);
    REQUIRE_FALSE(res.validate.has_value());
}

TEST_CASE("Parser + Validator: reject CL and chunked together", "[http][integration]")
{
    auto res = ParseAndValidate(
        "POST / HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Content-Length: 10\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "0\r\n"
        "\r\n"
    );

    REQUIRE(res.parse == HTTPParser::ParseResult::Done);
    REQUIRE(res.validate == ValidationResult::BadRequest);
}
