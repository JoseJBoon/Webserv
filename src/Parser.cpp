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

//  PUBLIC
void  Parser::parse()
{
  lexer_.resetIdxCurrentToken();
  currentToken_ = lexer_.current();
  if (isTrivia())
  {
    nextNonTrivia();
  }
  parseMainContext();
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

void  Parser::printConfigTree()
{
  
  lexer_.resetIdxCurrentToken();
  currentToken_ = lexer_.current();
  buildConfigTreeString();
  std::cout << "\n########################\n##### CONFIGS TREE #####\n########################\n\n"
  << configTree_ << "\n\n############################\n##### END CONFIGS TREE #####\n############################\n\n" << std::endl;
}

void  Parser::printConfigsDebug()
{
  std::cout << "\n##############################\n##### CONFIGS FILE DEBUG #####\n##############################\n\n";
  lexer_.resetIdxCurrentToken();
  currentToken_ = lexer_.current();
  while (currentToken_.kind != TokenKind::End)
  {
    if (currentToken_.error == true)
    {
      std::cout << red_ << currentToken_.lexeme << reset_;
    }
    else
    {
      std::cout << currentToken_.lexeme;
    }
    next();
  }
  std::cout << "\n\n##################################\n##### END CONFIGS FILE DEBUG #####\n##################################\n\n";
}


// PRIVATE
// helper functions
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

bool  Parser::isTrivia()
{
  return (currentToken_.kind == TokenKind::HorizontalWhiteSpace
    || currentToken_.kind == TokenKind::Comment
    || currentToken_.kind == TokenKind::VerticalWhiteSpace);
}

void  Parser::next()
{
  currentToken_ = lexer_.next();
}

void  Parser::nextNonTrivia()
{
  do
  {
    currentToken_ = lexer_.next();
  }
  while (isTrivia());
}

std::string  Parser::buildExpMessage(TokenKind expect)
{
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
  return (expected_message);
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


// accept-expect-unexpected idiom
bool  Parser::accept(TokenKind accept)
{
  if (currentToken_.kind == accept)
  {
    nextNonTrivia();
    return (true);
  }
  return (false);
}

bool  Parser::expect(TokenKind expect)
{
  if (accept(expect))
  {
    return (true);
  }
  unexpected(buildExpMessage(expect));
  return (false);
}

bool  Parser::unexpected(std::string_view expectedMessage)
{
  printError(expectedMessage);
  lexer_.setTokenErrorTrue();
  if (!isEnd())
  {
    nextNonTrivia();
  }
  return (true);
}


// parsing logic
Directive  Parser::parseDirective(Identifier context)
{
  Directive directive;

  directive.name = currentToken_.lexeme;
  directive.context = context;
  directive.error = false;
  nextNonTrivia();
  while (!isEndDirective() && !isEnd())
  {
    if (!isParam())
    {
      directive.error = unexpected(" expected: <Parameter>");
    }
    else
    {
      directive.params.emplace_back(currentToken_.lexeme);
      nextNonTrivia();
    }
  }
  directive.error = !expect(TokenKind::Semicolon) || directive.error;
  return (directive);
}

void  Parser::parseBlock(BlockDirective& blockDirective)
{
  blockDirective.error = !expect(TokenKind::LBrace) || blockDirective.error;
  while (!isEndBlock() && !isEnd())
  {
    if (isDirective())
    {
      blockDirective.directives.emplace_back(parseDirective(blockDirective.name));
    }
    else if (isBlockDirective())
    {
      blockDirective.nestedBlocks.emplace_back(parseBlockDirective(blockDirective.name));
    }
    else
    {
      blockDirective.error = unexpected(" expected: <Directive> or <BlockDirective>");
    }
  }
  blockDirective.error = !expect(TokenKind::RBrace) || blockDirective.error;
}

BlockDirective Parser::parseBlockDirective(Identifier context)
{
  BlockDirective  blockDirective;

  blockDirective.error = false;
  blockDirective.name = kindToIdentifier(currentToken_.kind);
  blockDirective.context = context;
  nextNonTrivia();
  while (!isStartBlock() && !isEnd())
  {
    if (!isParam())
    {
      blockDirective.error = unexpected(" expected: <Parameter> or `{`");
    }
    else
    {
      blockDirective.params.emplace_back(currentToken_.lexeme);
      nextNonTrivia();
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
      configs_.nestedBlocks.emplace_back(parseBlockDirective(Identifier::Main));
    }
    else if (isDirective())
    {
      configs_.directives.emplace_back(parseDirective(Identifier::Main));
    }
    else
    {
      configs_.error = unexpected(" expected: <Directive> or <BlockDirective>");
    }
  }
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


// build config tree string
void  Parser::appendError()
{
  configTree_.append(red_ + currentToken_.lexeme + reset_);
  nextNonTrivia();
}

void  Parser::appendCorrect()
{
  configTree_.append(currentToken_.lexeme);
  nextNonTrivia();
}

void  Parser::appendIndentation(int level)
{
  configTree_.append("\n");
  for (int i = 0; i < level; ++i)
  {
    configTree_.append("    ");
  }
}

void  Parser::appendSpace()
{
  configTree_.push_back(' ');
}

void  Parser::appendNL()
{
  configTree_.push_back('\n');
}

void  Parser::buildDirectiveString(int level)
{
  appendIndentation(level);
  appendCorrect();
  while (!isEndDirective() && !isEnd())
  {
    appendSpace();
    isParam() ? appendCorrect() : appendError();
  }
  if (isEndDirective())
  {
    appendCorrect();
  }
}

void  Parser::buildBlockDirectiveString(int level)
{
  appendNL();
  appendIndentation(level);
  appendCorrect();
  while (!isStartBlock() && !isEnd())
  {
    appendSpace();
    isParam() ? appendCorrect() : appendError();
  }
  if (isStartBlock())
  {
    appendSpace();
    appendCorrect();
  }
  while (!isEndBlock() && !isEnd())
  {
    if (isDirective())
    {
      buildDirectiveString(level + 1);
    }
    else if (isBlockDirective())
    {
      buildBlockDirectiveString(level + 1);
    }
    else
    {
      appendSpace();
      appendError();
    }
  }
  if (isEndBlock())
  {
    appendIndentation(level);
    appendCorrect();
    appendNL();
  }
}

void  Parser::buildConfigTreeString()
{
  int level = 0;

  while (!isEnd())
  {
    if (isBlockDirective())
    {
      buildBlockDirectiveString(level + 1);
    }
    else if (isDirective())
    {
      buildDirectiveString(level + 1);
    }
    else
    {
      appendIndentation(level + 1);
      appendError();
    }
  }
}
