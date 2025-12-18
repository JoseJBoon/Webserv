/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Parser.cpp                                          :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/02 10:37:01 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/02 10:37:02 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#include "config/Parser.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

#include "config/Lexer.hpp"

Parser::Parser(Lexer& lexer) : lexer_(lexer), num_events_(0), num_http_(0)
{
  currentToken_ = lexer_.Current();
}

//////////////////// PUBLIC ////////////////////
Node* Parser::Parse()
{
  ast_.name = Identifier::Main;
  while (!IsEof())
  {
    if (IsDirective())
    {
      ast_.directives.emplace_back(ParseDirective(Identifier::Main));
    }
    else if (IsBlockDirective())
    {
      //ValidateNumberOfEventsAndHttp(ast_);
      //ValidateContext(ast_);
      ast_.nestedBlocks.emplace_back(ParseBlockDirective(Identifier::Main));
    }

    else
    {
      Error("unexpected token", " expected: DIRECTIVE or BLOCKDIRECTIVE", true, ast_);
    }
  }
  return (&ast_);
}

void Parser::PrintDetailedAST()
{
  size_t level = 0;
  std::cout << "\n###############\n##### AST #####\n###############\n\n";
  if (ast_.error == true)
  {
    std::cout << kRed_ << "ERROR in main >>>\n" << kReset_;
  }
  std::cout << "CONFIGS:\n";
  for (auto dir : ast_.directives)
  {
    PrintDirective(dir, level + 1);
  }
  for (auto blockDir : ast_.nestedBlocks)
  {
    PrintBlockDirective(blockDir, level + 1);
  }
  if (ast_.error == true)
  {
    std::cout << kRed_ << "<<< ERROR in main\n" << kReset_;
  }
  std::cout << "\n###################\n##### END AST #####\n###################\n\n";
}

//////////////////// PRIVATE ////////////////////
//////////////////// helper functions ////////////////////
bool Parser::IsEof()
{
  return (currentToken_.kind == TokenKind::Eof);
}

bool Parser::IsBlockDirective()
{
  return (currentToken_.kind == TokenKind::Events || currentToken_.kind == TokenKind::Http ||
          currentToken_.kind == TokenKind::Server || currentToken_.kind == TokenKind::Location);
}

bool Parser::IsHttp()
{
  return (currentToken_.kind == TokenKind::Http);
}

bool Parser::IsEvents()
{
  return (currentToken_.kind == TokenKind::Events);
}

bool Parser::IsServer()
{
  return (currentToken_.kind == TokenKind::Server);
}

bool Parser::IsLocation()
{
  return (currentToken_.kind == TokenKind::Location);
}

bool Parser::IsLBrace()
{
  return (currentToken_.kind == TokenKind::LBrace);
}

bool Parser::IsRBrace()
{
  return (currentToken_.kind == TokenKind::RBrace);
}

bool Parser::IsDirective()
{
  return (currentToken_.kind == TokenKind::Listen || currentToken_.kind == TokenKind::Server_name ||
          currentToken_.kind == TokenKind::Root || currentToken_.kind == TokenKind::Index ||
          currentToken_.kind == TokenKind::Try_files || currentToken_.kind == TokenKind::Alias);
}

bool Parser::IsSemicolon()
{
  return (currentToken_.kind == TokenKind::Semicolon);
}

bool Parser::IsParam()
{
  return (currentToken_.kind == TokenKind::String || currentToken_.kind == TokenKind::Number);
}

Identifier Parser::TokenKindToIdentifier(TokenKind kind)
{
  switch (kind)
  {
    case TokenKind::Events:
      return (Identifier::Events);
    case TokenKind::Http:
      return (Identifier::Http);
    case TokenKind::Server:
      return (Identifier::Server);
    case TokenKind::Location:
      return (Identifier::Location);
    case TokenKind::Listen:
      return (Identifier::Listen);
    case TokenKind::Server_name:
      return (Identifier::Server_name);
    case TokenKind::Root:
      return (Identifier::Root);
    case TokenKind::Index:
      return (Identifier::Index);
    case TokenKind::Try_files:
      return (Identifier::Try_files);
    case TokenKind::Alias:
      return (Identifier::Alias);
    default:
      assert(false && "Invalid TokenKind passed to kindToIdentifier");
      __builtin_unreachable();
  }
}

void Parser::Next()
{
  currentToken_ = lexer_.Next();
}

void Parser::PrintError(std::string_view errorType, std::string_view expectedMessage)
{
  std::cerr << currentToken_.line << ":" << currentToken_.col << ": " << kRed_ << "error:" << kReset_ << " "
            << errorType << ": ";
  if (currentToken_.kind == TokenKind::Eof)
  {
    std::cerr << kRed_ << "EOF" << kReset_;
  }
  else
  {
    std::cerr << "`" << kRed_ << currentToken_.lexeme << kReset_ << "`";
  }
  std::cerr << expectedMessage << "\n";
}

void Parser::Error(std::string_view error_type, std::string_view message, bool skip, Node& node)
{
  PrintError(error_type, message);
  lexer_.SetTokenErrorTrue();
  node.error = true;
  if (skip && !IsEof())
  {
    Next();
  }
}

void Parser::ContextError(Node& blockDirective)
{
  Error("incorrect context", " not allowed in context " + IdentifierToString(blockDirective.name), false, blockDirective);
  //blockDirective.error = true;
}

//////////////////// validation ////////////////////
void Parser::ValidateContext(Node& blockDirective)
{
  switch (blockDirective.name)
  {
    case Identifier::Main:
    {
      if (!IsEvents() && !IsHttp())
      {
        ContextError(blockDirective);
      }
      break;
    }
    case Identifier::Events:
    {
      ContextError(blockDirective);
      break;
    }
    case Identifier::Http:
    {
      if (!IsServer())
      {
        ContextError(blockDirective);
      }
      break;
    }
    case Identifier::Server:
    {
      if (!IsLocation())
      {
        ContextError(blockDirective);
      }
      break;
    }
    case Identifier::Location:
    {
      ContextError(blockDirective);
      break;
    }
    default:
      assert(false && "Invalid Identifier passed to is_valid_context");
      __builtin_unreachable();
  }
}

void Parser::ValidateNumberOfEventsAndHttp(Node& blockDirective)
{
  if (IsEvents())
  {
    ++num_events_;
    if (num_events_ > 1)
    {
      Error("duplicate `events`", "", false, blockDirective);
      //blockDirective.error = true;
      return;
    }
  }
  if (IsHttp())
  {
    ++num_http_;
    if (num_http_ > 1)
    {
      Error("duplicate `http`", "", false, blockDirective);
      //blockDirective.error = true;
      return;
    }
  }
}

//////////////////// parsing logic ////////////////////
Node Parser::ParseDirective(Identifier context)
{
  Node directive;

  directive.name = TokenKindToIdentifier(currentToken_.kind);
  directive.context = context;
  //directive.token = &currentToken_;
  directive.lexeme = currentToken_.lexeme;
  directive.line = currentToken_.line;
  directive.col = currentToken_.col;
  Next();
  while (!IsSemicolon() && !IsEof())
  {
    if (!IsParam())
    {
      Error("unexpected token", " expected: PARAMETER", true, directive);
    }
    else
    {
      Node param;
      //param.token = &currentToken_;
      param.lexeme = currentToken_.lexeme;
      param.line = currentToken_.line;
      param.col = currentToken_.col;
      param.context = directive.name;
      directive.params.emplace_back(param);
      Next();
    }
  }
  if (IsSemicolon())
  {
    Next();
  }
  else
  {
    Error("unexpected token", " expected: `;`", true, directive);
  }
  return (directive);
}

void Parser::ParseLBrace(Node& blockDirective)
{
  if (IsLBrace())
  {
    Next();
  }
  else
  {
    do
    {
      Error("unexpected token", " expected: `{`", true, blockDirective);
    } while (!IsLBrace() && !IsEof());
    if (IsLBrace())
    {
      Next();
    }
  }
}

void Parser::ParseRBrace(Node& blockDirective)
{
  if (IsRBrace())
  {
    Next();
  }
  else
  {
    Error("unexpected token", " expected: `}`", true, blockDirective);
  }
}

void Parser::ParseBlock(Node& blockDirective)
{
  ParseLBrace(blockDirective);
  while (!IsRBrace() && !IsEof())
  {
    if (IsDirective())
    {
      blockDirective.directives.emplace_back(ParseDirective(blockDirective.name));
    }
    else if (IsBlockDirective())
    {
      //ValidateContext(blockDirective);
      //ValidateNumberOfEventsAndHttp(blockDirective);
      blockDirective.nestedBlocks.emplace_back(ParseBlockDirective(blockDirective.name));
    }
    else
    {
      Error("unexpected token", " expected: DIRECTIVE or BLOCKDIRECTIVE", true, blockDirective);
    }
  }
  ParseRBrace(blockDirective);
}

void Parser::ParseLocationParam(Node& blockDirective)
{
  if (blockDirective.name != Identifier::Location)
  {
    return;
  }
  while (!IsParam())
  {
    if (IsEof() || IsLBrace())
    {
      Error("unexpected token", " expected: PARAMETER", false, blockDirective);
      return;
    }
    Error("unexpected token", " expected: PARAMETER", true, blockDirective);
  }
  if (IsParam())
  {
    Node param;
    //param.token = &currentToken_;
    param.lexeme = currentToken_.lexeme;
    param.line = currentToken_.line;
    param.col = currentToken_.col;
    //param.token->error = true;
    blockDirective.params.emplace_back(param);
    Next();
  }
}

Node Parser::ParseBlockDirective(Identifier context)
{
  Node blockDirective;

  blockDirective.name = TokenKindToIdentifier(currentToken_.kind);
  blockDirective.context = context;
  //blockDirective.token = &currentToken_;
  blockDirective.lexeme = currentToken_.lexeme;
  blockDirective.line = currentToken_.line;
  blockDirective.col = currentToken_.col;
  Next();
  ParseLocationParam(blockDirective);
  ParseBlock(blockDirective);
  return (blockDirective);
}

//////////////////// print detailed AST ////////////////////
std::string Parser::MakeSpaces(size_t level)
{
  std::string spaces;
  for (size_t i = 0; i < level; ++i)
  {
    spaces.append("    ");
  }
  return (spaces);
}

std::string Parser::IdentifierToString(Identifier identifier)
{
  switch (identifier)
  {
    case Identifier::Main:
      return ("main");
    case Identifier::Listen:
      return ("listen");
    case Identifier::Server_name:
      return ("Server_name");
    case Identifier::Root:
      return ("root");
    case Identifier::Index:
      return ("index");
    case Identifier::Try_files:
      return ("try_files");
    case Identifier::Alias:
      return ("alias");
    case Identifier::Events:
      return ("events");
    case Identifier::Http:
      return ("http");
    case Identifier::Server:
      return ("server");
    case Identifier::Location:
      return ("location");
  }
  assert(false && "Invalid Identifier passed to identifierToString");
  __builtin_unreachable();
}

void Parser::PrintParam(std::string_view param, size_t level)
{
  std::string spaces = MakeSpaces(level);
  std::cout << spaces << "PARAM:   " << param << "\n";
}

void Parser::PrintDirective(const Node& directive, size_t level)
{
  std::string spaces = MakeSpaces(level);
  if (directive.error == true)
  {
    std::cout << "\n" << spaces << kRed_ << "ERROR >>>" << kReset_;
  }
  std::cout << "\n"
            << spaces << "DIRECTIVE:"
            << "   Name: " << IdentifierToString(directive.name) << "   Context: " << IdentifierToString(directive.context) << "\n";
  // for (auto param : directive.params)
  // {
  //   PrintParam(param.token->lexeme, level + 1);
  // }
  if (directive.error == true)
  {
    std::cout << spaces << kRed_ << "<<< ERROR\n" << kReset_;
  }
}

void Parser::PrintBlockDirective(const Node& blockDirective, size_t level)
{
  std::string spaces = MakeSpaces(level);
  if (blockDirective.error == true)
  {
    std::cout << "\n" << spaces << kRed_ << "ERROR in " << IdentifierToString(blockDirective.name) << " >>>" << kReset_;
  }
  std::cout << "\n"
            << spaces << "BLOCKDIRECTIVE:"
            << "   Name: " << IdentifierToString(blockDirective.name)
            << "   Context: " << IdentifierToString(blockDirective.context) << "\n";
  // for (auto param : blockDirective.params)
  // {
  //   PrintParam(param.token->lexeme, level + 1);
  // }
  for (auto dir : blockDirective.directives)
  {
    PrintDirective(dir, level + 1);
  }
  for (auto blockDir : blockDirective.nestedBlocks)
  {
    PrintBlockDirective(blockDir, level + 1);
  }
  if (blockDirective.error == true)
  {
    std::cout << spaces << kRed_ << "<<< ERROR in " << IdentifierToString(blockDirective.name) << kReset_ << "\n";
  }
}
