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
  , num_events_(0)
  , num_http_(0)
{
  currentToken_ = lexer_.current();
}

Parser::~Parser()
{

}

//  PUBLIC
void  Parser::parse()
{
  configs_.name = Identifier::Main;
  configs_.error = false;
  while (!isEof())
  {
    if (isDirective())
    {
      configs_.directives.emplace_back(parseDirective(Identifier::Main));
    }
    else if (isBlockDirective())
    {
      validate_num_events_http(configs_);
      validate_context(configs_);
      configs_.nestedBlocks.emplace_back(parseBlockDirective(Identifier::Main));
    }
    
    else
    {
      error("unexpected token", " expected: DIRECTIVE or BLOCKDIRECTIVE", true);
      configs_.error = true;
    }
  }
}

void  Parser::printDetailedAST()
{
  size_t  level = 0;
  std::cout << "\n###############\n##### AST #####\n###############\n\n";
  if (configs_.error == true)
  {
    std::cout << red_ << "ERROR in main >>>\n" << reset_;
  }
  std::cout << "CONFIGS:\n";
  for (auto dir : configs_.directives)
  {
    printDirective(dir, level + 1);
  }
  for (auto blockDir : configs_.nestedBlocks)
  {
    printBlockDirective(blockDir, level + 1);
  }
  if (configs_.error == true)
  {
    std::cout << red_ << "<<< ERROR in main\n" << reset_;
  }
  std::cout << "\n###################\n##### END AST #####\n###################\n\n";
}


// PRIVATE
// helper functions
bool  Parser::isEof()
{
  return (currentToken_.kind == TokenKind::Eof);
}

bool  Parser::isBlockDirective()
{
  return (currentToken_.kind == TokenKind::Events || currentToken_.kind == TokenKind::Http
    || currentToken_.kind == TokenKind:: Server || currentToken_.kind == TokenKind::Location);
}

bool  Parser::isHttp()
{
  return (currentToken_.kind == TokenKind::Http);
}

bool  Parser::isEvents()
{
  return (currentToken_.kind == TokenKind::Events);
}

bool  Parser::isServer()
{
  return (currentToken_.kind == TokenKind::Server);
}

bool  Parser::isLocation()
{
  return (currentToken_.kind == TokenKind::Location);
}

bool  Parser::isLBrace()
{
  return (currentToken_.kind == TokenKind::LBrace);
}

bool  Parser::isRBrace()
{
  return (currentToken_.kind == TokenKind::RBrace);
}

bool  Parser::isDirective()
{
  return (currentToken_.kind == TokenKind::String);
}

bool  Parser::isSemicolon()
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

void  Parser::next()
{
  currentToken_ = lexer_.next();
}

void  Parser::printError(std::string_view errorType, std::string_view expectedMessage)
{
  std::cerr << currentToken_.line << ":" << currentToken_.col << ": " << red_ << "error: " << reset_ << errorType << ": ";
  if (currentToken_.kind == TokenKind::Eof)
  {
    std::cerr << red_ << "EOF" << reset_;
  }
  else
  {
    std::cerr << "`" << red_ << currentToken_.lexeme << reset_ << "`";
  }
  std::cerr << expectedMessage << "\n";
}

void  Parser::error(std::string_view error_type, std::string_view message, bool skip)
{
  printError(error_type, message);
  lexer_.setTokenErrorTrue();
  if (skip)
  {
    if (!isEof())
    {
      next();
    }
  }
}

void  Parser::context_error(BlockDirective& blockDirective)
{
  error("incorrect context", " not allowed in context " + identifierToString(blockDirective.name), false);
  blockDirective.error = true;
}

void  Parser::validate_context(BlockDirective& blockDirective)
{
  switch (blockDirective.name)
  {
    case Identifier::Main:
    {
      if (!isEvents() && !isHttp())
      {
        context_error(blockDirective);
      }
      break;
    }
    case Identifier::Events:
    {
      context_error(blockDirective);
      break;
    }
    case Identifier::Http:
    {
      if (!isServer())
      {
        context_error(blockDirective);
      }
      break;
    }
    case Identifier::Server:
    {
      if (!isLocation())
      {
        context_error(blockDirective);
      }
      break;
    }
    case Identifier::Location:
    {
      context_error(blockDirective);
      break;
    }
    default:
      assert(false && "Invalid Identifier passed to is_valid_context");
      __builtin_unreachable();
  }
}

void  Parser::validate_num_events_http(BlockDirective& blockDirective)
{
  if (isEvents())
  {
    ++num_events_;
    if (num_events_ > 1)
    {
      error("duplicate `events`", "", false);
      blockDirective.error = true;
      return;
    }
  }
  if (isHttp())
  {
    ++num_http_;
    if (num_http_ > 1)
    {
      error("duplicate `http`", "", false);
      blockDirective.error = true;
      return;
    }
  }
}


// parsing logic
Directive  Parser::parseDirective(Identifier context)
{
  Directive directive;

  directive.name = currentToken_.lexeme;
  directive.context = context;
  directive.error = false;
  next();
  while (!isSemicolon() && !isEof())
  {
    if (!isParam())
    {
      error("unexpected token", " expected: PARAMETER", true);
      directive.error = true;
    }
    else
    {
      directive.params.emplace_back(currentToken_.lexeme);
      next();
    }
  }
  if (isSemicolon())
  {
    next();
  }
  else
  {
    error("unexpected token", " expected: `;`", true);
    directive.error = true;
  }
  return (directive);
}

void  Parser::parseLBrace(BlockDirective& blockDirective)
{
  if (isLBrace())
  {
    next();
  }
  else
  {
    blockDirective.error = true;
    do
    {
      error("unexpected token", " expected: `{`", true);
    }
    while (!isLBrace() && !isEof());
    if (isLBrace())
    {
      next();
    }
  }
}

void  Parser::parseRBrace(BlockDirective& blockDirective)
{
  if (isRBrace())
  {
    next();
  }
  else
  {
    blockDirective.error = true;
    error("unexpected token", " expected: `}`", true);
  }
}

void  Parser::parseBlock(BlockDirective& blockDirective)
{
  parseLBrace(blockDirective);
  while (!isRBrace() && !isEof())
  {
    if (isDirective())
    {
      blockDirective.directives.emplace_back(parseDirective(blockDirective.name));
    }
    else if (isBlockDirective())
    {
      validate_context(blockDirective);
      validate_num_events_http(blockDirective);
      blockDirective.nestedBlocks.emplace_back(parseBlockDirective(blockDirective.name));
    }
    else
    {
      error("unexpected token", " expected: DIRECTIVE or BLOCKDIRECTIVE", true);
      blockDirective.error = true;
    }
  }
  parseRBrace(blockDirective);
}

void  Parser::parseLocationParam(BlockDirective& blockDirective)
{
    if (blockDirective.name != Identifier::Location)
    {
      return;
    }
    while (!isParam())
    {
      if (isEof())
      {
        error("missing parameter", " expected: URI", false);
        blockDirective.error = true;
        return;
      }
      error("missing parameter", " expected: URI", false);
      blockDirective.error = true;
      if (isLBrace())
      {
        return;
      }
      next();
    }
    if (isParam())
    {
      blockDirective.params.emplace_back(currentToken_.lexeme);
      next();
    }
}

BlockDirective Parser::parseBlockDirective(Identifier context)
{
  BlockDirective  blockDirective;

  blockDirective.error = false;
  blockDirective.name = kindToIdentifier(currentToken_.kind);
  blockDirective.context = context;
  next();
  parseLocationParam(blockDirective);
  parseBlock(blockDirective);
  return (blockDirective);
}


// print detailed AST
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
      return ("main");
    case Identifier::Directive:
      return ("directive");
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

void  Parser::printParams(const std::vector<std::string>& params, size_t level)
{
  std::string spaces = makeSpaces(level);
  for (auto param : params)
  {
    std::cout << spaces << "PARAM:   " << param << "\n";
  }
}

void  Parser::printDirective(const Directive& directive, size_t level)
{
  std::string spaces = makeSpaces(level);
  if (directive.error == true)
  {
    std::cout << "\n" << spaces << red_ << "ERROR >>>" << reset_;
  }
  std::cout << "\n" << spaces << "DIRECTIVE:" << "   Name: " << directive.name
    << "   Context: " << identifierToString(directive.context) << "\n";
  printParams(directive.params, level + 1);
  if (directive.error == true)
  {
    std::cout << spaces << red_ << "<<< ERROR\n" << reset_;
  }
}

void  Parser::printBlockDirective(const BlockDirective& blockDirective, size_t level)
{
  std::string spaces = makeSpaces(level);
  if (blockDirective.error == true)
  {
    std::cout << "\n" << spaces << red_ << "ERROR in " << identifierToString(blockDirective.name) << " >>>" << reset_;
  }
  std::cout << "\n" << spaces << "BLOCKDIRECTIVE:" << "   Name: "
    << identifierToString(blockDirective.name) << "   Context: "
    << identifierToString(blockDirective.context) << "\n";
  printParams(blockDirective.params, level + 1);
  for (auto dir : blockDirective.directives)
  {
    printDirective(dir, level + 1);
  }
  for (auto blockDir : blockDirective.nestedBlocks)
  {
    printBlockDirective(blockDir, level + 1);
  }
  if (blockDirective.error == true)
  {
    std::cout << spaces << red_ << "<<< ERROR in " << identifierToString(blockDirective.name) << reset_ << "\n";
  }
}
