#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "catch_amalgamated.hpp"
#include "config/Lexer.hpp"

TEST_CASE("lexer.Current() returns current token", "[lexer]")
{
  std::string raw = "string";

  Lexer lexer(raw);
  lexer.Lex();

  Token current = lexer.Current();

  REQUIRE(current.kind == TokenKind::String);
  REQUIRE(current.lexeme == "string");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 0);
  REQUIRE(current.error == false);
}

TEST_CASE("lexer.Next() returns next token", "[lexer]")
{
  std::string raw = "string1                     string2";

  Lexer lexer(raw);
  lexer.Lex();

  Token current = lexer.Current();

  REQUIRE(current.kind == TokenKind::String);
  REQUIRE(current.lexeme == "string1");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 0);
  REQUIRE(current.error == false);

  current = lexer.Next();

  REQUIRE(current.kind == TokenKind::String);
  REQUIRE(current.lexeme == "string2");
  REQUIRE(current.leadingTrivia == "                     ");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 29);
  REQUIRE(current.idxTokenList == 1);
  REQUIRE(current.error == false);
}

TEST_CASE("lexer handles empty input correctly", "[lexer]")
{
  std::string raw = "";

  Lexer lexer(raw);
  lexer.Lex();

  Token current = lexer.Current();

  REQUIRE(current.kind == TokenKind::Eof);
  REQUIRE(current.lexeme == "");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 0);
  REQUIRE(current.error == false);
}

TEST_CASE("lexer handles whitespace correctly", "[lexer]")
{
  std::string raw = "                    \f\n\r\t\v";

  Lexer lexer(raw);
  lexer.Lex();

  Token current = lexer.Current();

  REQUIRE(current.kind == TokenKind::Eof);
  REQUIRE(current.lexeme == "");
  REQUIRE(current.leadingTrivia == "                    \f\n\r\t\v");
  REQUIRE(current.line == 3);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 0);
  REQUIRE(current.error == false);
}

TEST_CASE("lexer handles comments correctly", "[lexer]")
{
  std::string raw = "\n\n\n #comment  #comment\n#comment\n                     #this is the last comment      \n";

  Lexer lexer(raw);
  lexer.Lex();

  Token current = lexer.Current();

  REQUIRE(current.kind == TokenKind::Eof);
  REQUIRE(current.lexeme == "");
  REQUIRE(current.leadingTrivia == "\n\n\n #comment  #comment\n#comment\n                     #this is the last comment      \n");
  REQUIRE(current.line == 7);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 0);
  REQUIRE(current.error == false);
}

TEST_CASE("lexer.Lex() correctly constructs token structs for every kind of token", "[lexer]")
{
  std::string raw = "string 1234;{}#this is not a location token\n location http events server listen server_name  root   index    try_files #this is  not   an   alias    token      \n     alias client_max_body_size\nerror_page\nallowed_methods";

  Lexer lexer(raw);
  lexer.Lex();

  Token current = lexer.Current();

  REQUIRE(current.kind == TokenKind::String);
  REQUIRE(current.lexeme == "string");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 0);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Number);
  REQUIRE(current.lexeme == "1234");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 8);
  REQUIRE(current.idxTokenList == 1);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Semicolon);
  REQUIRE(current.lexeme == ";");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 12);
  REQUIRE(current.idxTokenList == 2);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::LBrace);
  REQUIRE(current.lexeme == "{");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 13);
  REQUIRE(current.idxTokenList == 3);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::RBrace);
  REQUIRE(current.lexeme == "}");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 1);
  REQUIRE(current.col == 14);
  REQUIRE(current.idxTokenList == 4);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Location);
  REQUIRE(current.lexeme == "location");
  REQUIRE(current.leadingTrivia == "#this is not a location token\n ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 2);
  REQUIRE(current.idxTokenList == 5);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Http);
  REQUIRE(current.lexeme == "http");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 11);
  REQUIRE(current.idxTokenList == 6);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Events);
  REQUIRE(current.lexeme == "events");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 16);
  REQUIRE(current.idxTokenList == 7);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Server);
  REQUIRE(current.lexeme == "server");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 23);
  REQUIRE(current.idxTokenList == 8);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Listen);
  REQUIRE(current.lexeme == "listen");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 30);
  REQUIRE(current.idxTokenList == 9);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Server_name);
  REQUIRE(current.lexeme == "server_name");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 37);
  REQUIRE(current.idxTokenList == 10);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Root);
  REQUIRE(current.lexeme == "root");
  REQUIRE(current.leadingTrivia == "  ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 50);
  REQUIRE(current.idxTokenList == 11);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Index);
  REQUIRE(current.lexeme == "index");
  REQUIRE(current.leadingTrivia == "   ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 57);
  REQUIRE(current.idxTokenList == 12);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Try_files);
  REQUIRE(current.lexeme == "try_files");
  REQUIRE(current.leadingTrivia == "    ");
  REQUIRE(current.line == 2);
  REQUIRE(current.col == 66);
  REQUIRE(current.idxTokenList == 13);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Alias);
  REQUIRE(current.lexeme == "alias");
  REQUIRE(current.leadingTrivia == " #this is  not   an   alias    token      \n     ");
  REQUIRE(current.line == 3);
  REQUIRE(current.col == 6);
  REQUIRE(current.idxTokenList == 14);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Client_max_body_size);
  REQUIRE(current.lexeme == "client_max_body_size");
  REQUIRE(current.leadingTrivia == " ");
  REQUIRE(current.line == 3);
  REQUIRE(current.col == 12);
  REQUIRE(current.idxTokenList == 15);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Error_page);
  REQUIRE(current.lexeme == "error_page");
  REQUIRE(current.leadingTrivia == "\n");
  REQUIRE(current.line == 4);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 16);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Allowed_methods);
  REQUIRE(current.lexeme == "allowed_methods");
  REQUIRE(current.leadingTrivia == "\n");
  REQUIRE(current.line == 5);
  REQUIRE(current.col == 1);
  REQUIRE(current.idxTokenList == 17);
  REQUIRE(current.error == false);
  current = lexer.Next();
  REQUIRE(current.kind == TokenKind::Eof);
  REQUIRE(current.lexeme == "");
  REQUIRE(current.leadingTrivia == "");
  REQUIRE(current.line == 5);
  REQUIRE(current.col == 16);
  REQUIRE(current.idxTokenList == 18);
  REQUIRE(current.error == false);
}

TEST_CASE("Lexer.SetTokenErrorTrue() sets error flag of token at index to true", "[lexer]")
{
  std::string raw = "string";

  Lexer lexer(raw);
  lexer.Lex();

  REQUIRE(lexer.GetTokenError(0) == false);
  lexer.SetTokenErrorTrue(0);
  REQUIRE(lexer.GetTokenError(0) == true);

  REQUIRE(lexer.GetTokenError(1) == false);
  lexer.SetTokenErrorTrue(1);
  REQUIRE(lexer.GetTokenError(1) == true);
}

// TEST_CASE("lexer.PrintTokenList() prints expected token list for test.conf", "[lexer]")
// {
//   std::ifstream infile("tests/config/lexer_test_files/valid/test.conf");
//   REQUIRE(infile.is_open());

//   std::stringstream configBuffer;
//   configBuffer << infile.rdbuf();
//   std::string configText = configBuffer.str();

//   Lexer lexer(configText);
//   lexer.Lex();

//   std::stringstream buffer;

//   auto* oldBuf = std::cout.rdbuf(buffer.rdbuf());
//   lexer.PrintTokenList();
//   std::cout.rdbuf(oldBuf);
//   std::string actual = buffer.str();

//   std::ifstream expectedFile("tests/config/lexer_test_files/valid/expected/test_expected");
//   REQUIRE(expectedFile.is_open());

//   std::stringstream expectedBuffer;
//   expectedBuffer << expectedFile.rdbuf();
//   std::string expected = expectedBuffer.str();

//   REQUIRE(actual == expected);
// }

// TEST_CASE("lexer.PrintTokenList() prints expected token list for test_comments.conf", "[lexer]")
// {
//   std::ifstream infile("tests/config/lexer_test_files/valid/test_comments.conf");
//   REQUIRE(infile.is_open());

//   std::stringstream configBuffer;
//   configBuffer << infile.rdbuf();
//   std::string configText = configBuffer.str();

//   Lexer lexer(configText);
//   lexer.Lex();

//   std::stringstream buffer;

//   auto* oldBuf = std::cout.rdbuf(buffer.rdbuf());
//   lexer.PrintTokenList();
//   std::cout.rdbuf(oldBuf);
//   std::string actual = buffer.str();

//   std::ifstream expectedFile("tests/config/lexer_test_files/valid/expected/test_comments_expected");
//   REQUIRE(expectedFile.is_open());

//   std::stringstream expectedBuffer;
//   expectedBuffer << expectedFile.rdbuf();
//   std::string expected = expectedBuffer.str();

//   REQUIRE(actual == expected);
// }

// TEST_CASE("lexer.PrintTokenList() prints expected token list for test_whitespace.conf", "[lexer]")
// {
//   std::ifstream infile("tests/config/lexer_test_files/valid/test_whitespace.conf");
//   REQUIRE(infile.is_open());

//   std::stringstream configBuffer;
//   configBuffer << infile.rdbuf();
//   std::string configText = configBuffer.str();

//   Lexer lexer(configText);
//   lexer.Lex();

//   std::stringstream buffer;

//   auto* oldBuf = std::cout.rdbuf(buffer.rdbuf());
//   lexer.PrintTokenList();
//   std::cout.rdbuf(oldBuf);
//   std::string actual = buffer.str();

//   std::ifstream expectedFile("tests/config/lexer_test_files/valid/expected/test_whitespace_expected");
//   REQUIRE(expectedFile.is_open());

//   std::stringstream expectedBuffer;
//   expectedBuffer << expectedFile.rdbuf();
//   std::string expected = expectedBuffer.str();

//   REQUIRE(actual == expected);
// }
