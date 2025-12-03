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
    std::cout << red_ << "ERROR in context main\n" << reset_;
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
bool  Parser::isEnd()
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

bool  Parser::expect(TokenKind expect, SyntacticContext context)
{
  if (accept(expect))
  {
    return (true);
  }
  std::string expected_message;
  expected_message.append(" expected: ");
  if (expect == TokenKind::LBrace)
  {
    expected_message.append("`{`");
  }
  else if (expect == TokenKind::RBrace)
  {
    expected_message.append("`}`");
  }
  else if (expect == TokenKind::Semicolon)
  {
    expected_message.append("`;`");
  }
  unexpected(context, expected_message);
  return (false);
}

void  Parser::printError(std::string_view expectedMessage)
{
  std::string message;
  message.append(std::to_string(static_cast<int>(currentToken_.line)));
  message.append(":");
  message.append(std::to_string(static_cast<int>(currentToken_.col)));
  message.append(": " + red_ + "error:" + reset_ + " unexpected token: ");
  if (currentToken_.kind == TokenKind::End)
  {
    message.append(red_ + "EOF" + reset_);
  }
  else
  {
    message.append("`" + red_);
    message.append(currentToken_.lexeme);
    message.append(reset_ + "`");
  }
  message.append(expectedMessage);
  std::cerr << message << std::endl;
}

bool  Parser::unexpected(SyntacticContext context, std::string_view expectedMessage)
{
  printError(expectedMessage);
  panicRecovery(context);
  return (true);
}

void  Parser::panicRecoveryBlock()
{
  int count = 1;
  while (!isEnd() && count > 0)
  {
    next();
    if (isStartBlock())
    {
      ++count;
    }
    else if (isEndBlock())
    {
      --count;
    }
  }
}

void  Parser::panicRecovery(SyntacticContext context)
{
  switch (context)
  {
    case SyntacticContext::Main:
      next();
      break;
    case SyntacticContext::Directive:
      next();
      break;
    case SyntacticContext::Block:
      panicRecoveryBlock();
      next();
      break;
    case SyntacticContext::BlockParams:
      next();
      break;
  }
}

Directive  Parser::parseDirective(Identifier context)
{
  Directive directive;

  directive.name = currentToken_.lexeme;
  directive.context = context;
  directive.error = false;
  next();
  while (!isEndDirective() && !isEnd())
  {
    if (!isParam())
    {
      directive.error = unexpected(SyntacticContext::Directive, " expected: <Parameter>");
    }
    else
    {
      directive.params.push_back(currentToken_.lexeme);
      next();
    }
  }
  directive.error = !expect(TokenKind::Semicolon, SyntacticContext::Directive) || directive.error;
  return (directive);
}

void  Parser::parseBlock(BlockDirective& blockDirective)
{
  blockDirective.error = !expect(TokenKind::LBrace, SyntacticContext::Block) || blockDirective.error;
  while (!isEndBlock() && !isEnd())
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
      blockDirective.error = unexpected(SyntacticContext::Block, " expected: <Directive> or <BlockDirective>");
    }
  }
  blockDirective.error = !expect(TokenKind::RBrace, SyntacticContext::Block) || blockDirective.error;
}

BlockDirective Parser::parseBlockDirective(Identifier context)
{
  BlockDirective  blockDirective;

  blockDirective.error = false;
  blockDirective.name = kindToIdentifier(currentToken_.kind);
  blockDirective.context = context;
  next();
  while (!isStartBlock() && !isEnd())
  {
    if (!isParam())
    {
      blockDirective.error = unexpected(SyntacticContext::BlockParams, " expected: <Parameter>");
    }
    else
    {
      blockDirective.params.push_back(currentToken_.lexeme);
      next();
    }
  }
  parseBlock(blockDirective);
  return (blockDirective);
}

void  Parser::parseMainContext()
{
  configs_.name = Identifier::Main;
  configs_.error = false;
  while (!isEnd())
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
      configs_.error = unexpected(SyntacticContext::Main, " expected: <Directive> or <BlockDirective>");
    }
  }
}

// printing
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
