#include <iostream>
#include <sstream>
#include <string>
#include <fstream>

#include "catch_amalgamated.hpp"
#include "config/Lexer.hpp"
#include "config/Parser.hpp"

TEST_CASE("parser.Parse() parses correct tree without printing errors", "[parser]")
{
  std::string raw = "listen 1234param;events{listen param;} http{root param;                    server {alias param;location param{index param 1234param;}}} alias param;";

  Lexer lexer(raw);
  lexer.Lex();

  Parser parser(lexer);

  std::stringstream buffer;

  auto* oldBuf = std::cerr.rdbuf(buffer.rdbuf());

  parser.Parse();
  std::cerr.rdbuf(oldBuf);
  std::string output = buffer.str();

  REQUIRE(output.empty());
}

TEST_CASE("parser.Parse() correctly sets token error flags for misplaced semicolons", "[parser]")
{
  std::string raw = ";listen 1234param;events{listen param;} http{root param;\n;                    server {alias param;location param{index param 1234param;}}} alias param;;";

  Lexer lexer(raw);
  lexer.Lex();

  Parser parser(lexer);

  std::stringstream buffer;

  auto* oldBuf = std::cerr.rdbuf(buffer.rdbuf());

  parser.Parse();

  std::cerr.rdbuf(oldBuf);
  std::string output = buffer.str();

  REQUIRE(!output.empty());
  
  REQUIRE(lexer.GetTokenError(0) == true);
  REQUIRE(lexer.GetTokenError(1) == false);
  REQUIRE(lexer.GetTokenError(2) == false);
  REQUIRE(lexer.GetTokenError(3) == false);
  REQUIRE(lexer.GetTokenError(4) == false);
  REQUIRE(lexer.GetTokenError(5) == false);
  REQUIRE(lexer.GetTokenError(6) == false);
  REQUIRE(lexer.GetTokenError(7) == false);
  REQUIRE(lexer.GetTokenError(8) == false);
  REQUIRE(lexer.GetTokenError(9) == false);
  REQUIRE(lexer.GetTokenError(10) == false);
  REQUIRE(lexer.GetTokenError(11) == false);
  REQUIRE(lexer.GetTokenError(12) == false);
  REQUIRE(lexer.GetTokenError(13) == false);
  REQUIRE(lexer.GetTokenError(14) == false);
  REQUIRE(lexer.GetTokenError(15) == true);
  REQUIRE(lexer.GetTokenError(16) == false);
  REQUIRE(lexer.GetTokenError(17) == false);
  REQUIRE(lexer.GetTokenError(18) == false);
  REQUIRE(lexer.GetTokenError(19) == false);
  REQUIRE(lexer.GetTokenError(20) == false);
  REQUIRE(lexer.GetTokenError(21) == false);
  REQUIRE(lexer.GetTokenError(22) == false);
  REQUIRE(lexer.GetTokenError(23) == false);
  REQUIRE(lexer.GetTokenError(24) == false);
  REQUIRE(lexer.GetTokenError(25) == false);
  REQUIRE(lexer.GetTokenError(26) == false);
  REQUIRE(lexer.GetTokenError(27) == false);
  REQUIRE(lexer.GetTokenError(28) == false);
  REQUIRE(lexer.GetTokenError(29) == false);
  REQUIRE(lexer.GetTokenError(30) == false);
  REQUIRE(lexer.GetTokenError(31) == false);
  REQUIRE(lexer.GetTokenError(32) == false);
  REQUIRE(lexer.GetTokenError(33) == false);
  REQUIRE(lexer.GetTokenError(34) == true);
  REQUIRE(lexer.GetTokenError(35) == false);
}

TEST_CASE("multi_error02.conf", "[parser]")
{
  std::string raw = "42;42;42;42;42;listen ;{}listen param param param;;listen param param param;http { server { location /path/ { listen 42;}http}}";

  Lexer lexer(raw);
  lexer.Lex();

  Parser parser(lexer);

  std::stringstream buffer;

  auto* oldBuf = std::cerr.rdbuf(buffer.rdbuf());

  parser.Parse();

  std::cerr.rdbuf(oldBuf);
  std::string output = buffer.str();

  REQUIRE(!output.empty());

  std::set<std::size_t> errorsIdx{0,1,2,3,4,5,6,7,8,9,12,13,19,37,38,39};

  for (size_t i = 0; i <= 39; ++i)
  {
    if (errorsIdx.count(i) != 0)
    {
      CAPTURE(i);
      REQUIRE(lexer.GetTokenError(i) == true);
    }
    else
    {
      CAPTURE(i);
      REQUIRE(lexer.GetTokenError(i) == false);
    }
  }
}