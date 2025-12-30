#include "catch_amalgamated.hpp"
#include "http/HTTPParser.hpp"

TEST_CASE("HTTPParser::Parse - Basic Request", "[httpparser]")
{
    HTTPParser parser;
    std::string request = "GET /index.html HTTP/1.1\r\n"
    "Host: example.com\r\n"
    "User-Agent: test-client/1.0\r\n"
    "\r\n";
    auto result = parser.Parse(request);

    REQUIRE(result == HTTPParser::ParseResult::Done);
    REQUIRE(parser.IsComplete() == true);
    REQUIRE(parser.HasError() == false);
}

TEST_CASE("HTTPParser::Parse - Incomplete Request", "[httpparser]")
{
    HTTPParser parser;
    std::string request =
        "GET / HTTP/1.1\r\n"
        "Host: example.com\r\n";

    auto result = parser.Parse(request);

    REQUIRE(result == HTTPParser::ParseResult::NeedMoreData);
    REQUIRE(parser.HasError() == false);
    REQUIRE(parser.IsComplete() == false);
}


TEST_CASE("HTTPParser::Parse - Invalid Request", "[httpparser]")
{
    HTTPParser parser;
    std::string request = "INVALID REQUEST\r\n\r\n";

    auto result = parser.Parse(request);

    REQUIRE(result == HTTPParser::ParseResult::Error);
    REQUIRE(parser.HasError() == true);
}
