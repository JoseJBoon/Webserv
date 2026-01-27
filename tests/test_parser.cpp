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

TEST_CASE("parser.Parse() prints correct errors for misplaced semicolons", "[parser]")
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

  std::string expected =
      "1:1: \033[31merror:\033[0m unexpected token: `\033[31m;\033[0m` expected: DIRECTIVE or BLOCKDIRECTIVE\n"
      "2:1: \033[31merror:\033[0m unexpected token: `\033[31m;\033[0m` expected: DIRECTIVE or BLOCKDIRECTIVE\n"
      "2:95: \033[31merror:\033[0m unexpected token: `\033[31m;\033[0m` expected: DIRECTIVE or BLOCKDIRECTIVE\n";
  
  REQUIRE(output == expected);
}

TEST_CASE("parser.Parse() correctly sets token error flags for misplaced semicolons", "[parser]")
{
  std::string raw = ";listen 1234param;events{listen param;} http{root param;\n;                    server {alias param;location param{index param 1234param;}}} alias param;;";

  Lexer lexer(raw);
  lexer.Lex();

  Parser parser(lexer);

  std::ofstream nullStream;
  auto* oldBuf = std::cerr.rdbuf(nullStream.rdbuf());

  parser.Parse();

  std::cerr.rdbuf(oldBuf);
  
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

// TEST_CASE("parser.PrintDetailedAST() correctly prints tree for valid input", "[parser]")
// {
//   std::string raw =
//       "directive 1234param;events{directive param;}http{directive param;server{directive param;location "
//       "param{directive param 1234param;}}}";

//   Lexer lexer(raw);
//   lexer.Lex();

//   Parser parser(lexer);

//   std::stringstream buffer;

//   auto* oldBuf = std::cout.rdbuf(buffer.rdbuf());

//   parser.Parse();
//   parser.PrintDetailedAST();
//   std::cout.rdbuf(oldBuf);
//   std::string output = buffer.str();

//   std::string expected =
//       "\n"
//       "###############\n"
//       "##### AST #####\n"
//       "###############\n"
//       "\n"
//       "CONFIGS:\n"
//       "\n"
//       "    DIRECTIVE:   Name: directive   Context: main\n"
//       "        PARAM:   1234param\n"
//       "\n"
//       "    BLOCKDIRECTIVE:   Name: events   Context: main\n"
//       "\n"
//       "        DIRECTIVE:   Name: directive   Context: events\n"
//       "            PARAM:   param\n"
//       "\n"
//       "    BLOCKDIRECTIVE:   Name: http   Context: main\n"
//       "\n"
//       "        DIRECTIVE:   Name: directive   Context: http\n"
//       "            PARAM:   param\n"
//       "\n"
//       "        BLOCKDIRECTIVE:   Name: server   Context: http\n"
//       "\n"
//       "            DIRECTIVE:   Name: directive   Context: server\n"
//       "                PARAM:   param\n"
//       "\n"
//       "            BLOCKDIRECTIVE:   Name: location   Context: server\n"
//       "                PARAM:   param\n"
//       "\n"
//       "                DIRECTIVE:   Name: directive   Context: location\n"
//       "                    PARAM:   param\n"
//       "                    PARAM:   1234param\n"
//       "\n"
//       "###################\n"
//       "##### END AST #####\n"
//       "###################\n"
//       "\n";

//   REQUIRE(output == expected);
// }
