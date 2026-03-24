#include <iostream>
#include <sstream>
#include <string>
#include <fstream>

#include "catch_amalgamated.hpp"
#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Validator.hpp"
#include "config/ValidatorIpPort.hpp"
#include "config/Builder.hpp"

TEST_CASE("GetError() -> false", "[ServerRegistry]")
{
  std::string raw = "\n"
                    "http {\n"
                    "\n"
                    "  server {\n"
                    "    listen 8080;\n"
                    "    server_name example0.com;\n"
                    "\n"
                    "  }\n"
                    "  server {\n"
                    "    listen 8081;\n"
                    "    server_name example1.com;\n"
                    "\n"
                    "  }\n"
                    "  server {\n"
                    "    listen 8082;\n"
                    "    server_name example2.com;\n"
                    "\n"
                    "  }\n"
                    "}\n";

  std::stringstream buffer;
  auto* oldBuf = std::cerr.rdbuf(buffer.rdbuf());
  Lexer lexer;
  lexer.Lex(raw);
  Parser parser(lexer);
  parser.Parse();
  ValidatorIpPort validatorIpPort;
  Validator validator(lexer, parser, validatorIpPort);
  validator.ValidateAst();
  Builder builder(lexer, parser, validatorIpPort);
  builder.Build();
  lexer.PrintErrorMessages();
  std::string output = buffer.str();std::cerr.rdbuf(oldBuf);

  REQUIRE(output.empty() == true);
  REQUIRE(lexer.GetError() == false);
  REQUIRE(parser.GetError() == false);
  REQUIRE(validator.GetError() == false);
  REQUIRE(builder.GetError() == false);
}


TEST_CASE("GetError() -> true", "[ServerRegistry]")
{
  std::string raw = "\n"
                    "http {\n"
                    "\n"
                    "  server {\n"
                    "    listen 8080;\n"
                    "    server_name example0.com;\n"
                    "\n"
                    "  }\n"
                    "  server {\n"
                    "    listen 8080;\n"
                    "    server_name example1.com;\n"
                    "\n"
                    "  }\n"
                    "  server {\n"
                    "    listen 8081;\n"
                    "    listen 8081;\n"
                    "    server_name example2.com;\n"
                    "\n"
                    "  }\n"
                    "}\n";

  std::stringstream buffer;
  auto* oldBuf = std::cerr.rdbuf(buffer.rdbuf());
  Lexer lexer;
  lexer.Lex(raw);
  Parser parser(lexer);
  parser.Parse();
  ValidatorIpPort validatorIpPort;
  Validator validator(lexer, parser, validatorIpPort);
  validator.ValidateAst();
  Builder builder(lexer, parser, validatorIpPort);
  builder.Build();
  lexer.PrintErrorMessages();
  std::string output = buffer.str();std::cerr.rdbuf(oldBuf);

  REQUIRE(output.empty() == false);
  REQUIRE(lexer.GetError() == false);
  REQUIRE(parser.GetError() == false);
  REQUIRE(validator.GetError() == false);
  REQUIRE(builder.GetError() == true);
}