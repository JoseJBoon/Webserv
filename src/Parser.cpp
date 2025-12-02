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


#include "Parser.hpp"

Parser::Parser(Lexer& lexer)
  : lexer_(lexer)
{
  currentToken_ = lexer_.current();
}

Parser::~Parser()
{

}

// public
// parsing
void  Parser::parse()
{
  parseMainContext();
}

void  Parser::printDetailedAST()
{
  size_t  level = 0;
  std::cout << "\n########################\n##### CONFIGS TREE #####\n########################\n";
  std::cout << "\nCONFIGS:\n";
  if (configs_.error == true)
  {
    std::cout << "ERROR!\n";
  }
  for (auto dir : configs_.directives)
  {
    printDirective(dir, level + 1);
  }
  for (auto blockDir : configs_.nestedBlocks)
  {
    printBlockDirective(blockDir, level + 1);
  }
  std::cout << "\n############################\n##### END CONFIGS TREE #####\n############################\n\n";
}

// private
bool  Parser::isEndMain()
{
  return (currentToken_.kind == TokenKind::End);
}

bool  Parser::isBlockDirective()
{
  return (currentToken_.kind == TokenKind::Events || currentToken_.kind == TokenKind::Http
    || currentToken_.kind == TokenKind:: Server || currentToken_.kind == TokenKind::Location);
}

bool  Parser::isStartBlock()
{
  return (currentToken_.kind == TokenKind::LBrace);
}

bool  Parser::isEndBlock()
{
  return (currentToken_.kind == TokenKind::RBrace);
}

bool  Parser::isDirective()
{
  return (currentToken_.kind == TokenKind::String);
}

bool  Parser::isEndDirective()
{
  return (currentToken_.kind == TokenKind::Semicolon);
}

bool  Parser::isParam()
{
  return (currentToken_.kind == TokenKind::String || currentToken_.kind == TokenKind::Number);
}

Identifier  Parser::kindToIdentifier(TokenKind kind)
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
    default:
      assert(false && "Invalid TokenKind passed to kindToIdentifier");
      __builtin_unreachable();
  }
}

std::string Parser::makeSpaces(size_t level)
{
  std::string spaces;
  for (size_t i = 0; i < level; ++i)
  {
    spaces.append("    ");
  }
  return (spaces);
}

std::string Parser::identifierToString(Identifier identifier)
{
  switch (identifier)
  {
    case Identifier::Main:
      return ("main context");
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

void  Parser::next()
{
  currentToken_ = lexer_.next();
}

bool  Parser::accept(TokenKind accept)
{
  if (currentToken_.kind == accept)
  {
    next();
    return (true);
  }
  return (false);
}

bool  Parser::expect(TokenKind expect, std::unordered_set<TokenKind> followSet)
{
  if (accept(expect))
  {
    return (true);
  }
  unexpected(followSet);
  return (false);
}

bool  Parser::unexpected(std::unordered_set<TokenKind> followSet)
{
  std::string message;
  message.append(std::to_string(static_cast<int>(currentToken_.line)));
  message.append(":");
  message.append(std::to_string(static_cast<int>(currentToken_.col)));
  message.append(": error: unexpected token: ");
  if (currentToken_.kind == TokenKind::End)
  {
    message.append("EOF");
  }
  else
  {
    message.append("`");
    message.append(currentToken_.lexeme);
    message.append("`");
  }
  std::cerr << message << std::endl;
  panic_recovery(followSet);
  return (true);
  //throw std::runtime_error(message);
  // to do: use logger?
}

void  Parser::panic_recovery(std::unordered_set<TokenKind> followSet)
{
  while (followSet.find(currentToken_.kind) == followSet.end() && currentToken_.kind != TokenKind::End)
  {
    next();
  }
  if (currentToken_.kind != TokenKind::End)
  {
    next();
  }
}

void  Parser::parseParams(Directive& directive)
{
  while (isParam() && !isEndMain())
  {
    directive.params.push_back(currentToken_.lexeme);
    next();
  }
}

void  Parser::parseParams(BlockDirective& blockDirective)
{
  while (isParam() && !isEndMain())
  {
    blockDirective.params.push_back(currentToken_.lexeme);
    next();
  }
}

Directive  Parser::parseDirective(Identifier context)
{
  Directive directive;

  directive.name = currentToken_.lexeme;
  directive.context = context;
  directive.error = false;
  directive.error = !expect(TokenKind::String, followSetDir_);
  parseParams(directive);
  directive.error = !expect(TokenKind::Semicolon, followSetDir_);
  return (directive);
}

void  Parser::parseBlock(BlockDirective& blockDirective)
{
  blockDirective.error = !expect(TokenKind::LBrace, followSetBlockDir_);
  while (!isEndBlock() && !isEndMain())
  {
    if (isDirective())
    {
      blockDirective.directives.push_back(parseDirective(blockDirective.name));
    }
    else if (isBlockDirective())
    {
      blockDirective.nestedBlocks.push_back(parseBlockDirective(blockDirective.name));
    }
    else
    {
      blockDirective.error = unexpected(followSetBlockDir_);
    }
  }
  blockDirective.error = !expect(TokenKind::RBrace, followSetBlockDir_);
}

BlockDirective Parser::parseBlockDirective(Identifier context)
{
  BlockDirective  blockDirective;

  blockDirective.error = false;
  blockDirective.name = kindToIdentifier(currentToken_.kind);
  blockDirective.context = context;
  next();
  parseParams(blockDirective);
  parseBlock(blockDirective);
  return (blockDirective);
}

void  Parser::parseMainContext()
{
  configs_.name = Identifier::Main;
  configs_.error = false;
  while (!isEndMain())
  {
    if (isBlockDirective())
    {
      configs_.nestedBlocks.push_back(parseBlockDirective(Identifier::Main));
    }
    else if (isDirective())
    {
      configs_.directives.push_back(parseDirective(Identifier::Main));
    }
    else
    {
      configs_.error = unexpected(followSetMain_);
    }
  }
}

// printing
void  Parser::printParams(const std::vector<std::string>& params, size_t level)
{
  std::string spaces = makeSpaces(level);
  std::cout << spaces << "PARAMS:\n";
  for (auto param : params)
  {
    std::cout << spaces << param << "\n";
  }
}

void  Parser::printDirective(const Directive& directive, size_t level)
{
  std::string spaces = makeSpaces(level);
  std::cout << "\n" << spaces << "DIRECTIVE:\n";
  if (directive.error == true)
  {
    std::cout << spaces << "ERROR!\n";
  }
  std::cout << spaces << "Name: " << directive.name << "\n"
    << spaces << "Context: " << identifierToString(directive.context) << "\n";
  printParams(directive.params, level + 1);
}

void  Parser::printBlockDirective(const BlockDirective& blockDirective, size_t level)
{
  std::string spaces = makeSpaces(level);
  std::cout << "\n" << spaces << "BLOCKDIRECTIVE:\n";
  if (blockDirective.error == true)
  {
    std::cout << spaces << "ERROR!\n";
  }
  std::cout << spaces << "Name: " << identifierToString(blockDirective.name) << "\n"
    << spaces << "Context: " << identifierToString(blockDirective.context) << "\n";
  printParams(blockDirective.params, level + 1);
  for (auto dir : blockDirective.directives)
  {
    printDirective(dir, level + 1);
  }
  for (auto blockDir : blockDirective.nestedBlocks)
  {
    printBlockDirective(blockDir, level + 1);
  }
}
