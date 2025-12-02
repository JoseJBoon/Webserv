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
  , hasHttp_(false)
  , hasEvents_(false)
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
  std::cout << "CONIFGS:\n";
  for (auto dir : configs_.directives)
  {
    printDirective(dir, level + 1);
  }
  for (auto blockDir : configs_.nestedBlocks)
  {
    printBlockDirective(blockDir, level + 1);
  }
}

// private
bool  Parser::isEndMain()
{
  return (currentToken_.kind == TokenKind::End);
}

bool  Parser::isValidBlockDirective(Identifier context)
{
  switch (context)
  {
    case Identifier::Main:
      return ((currentToken_.kind == TokenKind::Events && hasEvents_ == false)
        || (currentToken_.kind == TokenKind::Http && hasHttp_ == false));
    case Identifier::Events:
      return (false);
    case Identifier::Http:
      return (currentToken_.kind == TokenKind::Server);
    case Identifier::Server:
      return (currentToken_.kind == TokenKind::Location);
    case Identifier::Location:
      return (false);
  }
  assert(false && "Invalid Identifier passed to isValidBlockDirective");
  __builtin_unreachable();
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

void  Parser::registerHttpEvents()
{
  if (currentToken_.kind == TokenKind::Http)
  {
    hasHttp_ = true;
  }
  else if (currentToken_.kind == TokenKind::Events)
  {
    hasEvents_ = true;
  }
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

bool  Parser::expect(TokenKind expect)
{
  if (accept(expect))
  {
    return (true);
  }
  unexpected();
  return (false);
}

void  Parser::unexpected()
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
  throw std::runtime_error(message);
  // to do: use logger?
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
  expect(TokenKind::String);
  parseParams(directive);
  expect(TokenKind::Semicolon);
  return (directive);
}

void  Parser::parseBlock(BlockDirective& blockDirective)
{
  expect(TokenKind::LBrace);
  while (!isEndBlock() && !isEndMain())
  {
    if (isDirective())
    {
      blockDirective.directives.push_back(parseDirective(blockDirective.name));
    }
    else if (isValidBlockDirective(blockDirective.name))
    {
      blockDirective.nestedBlocks.push_back(parseBlockDirective(blockDirective.name));
    }
    else
    {
      unexpected();
    }
  }
  expect(TokenKind::RBrace);
}

BlockDirective Parser::parseBlockDirective(Identifier context)
{
  BlockDirective  blockDirective;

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
  while (!isEndMain())
  {
    if (isValidBlockDirective(Identifier::Main))
    {
      registerHttpEvents();
      configs_.nestedBlocks.push_back(parseBlockDirective(Identifier::Main));
    }
    else if (isDirective())
    {
      configs_.directives.push_back(parseDirective(Identifier::Main));
    }
    else
    {
      unexpected();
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
  std::cout << "\n" << spaces << "DIRECTIVE:\n"
    << spaces << "Name: " << directive.name << "\n"
    << spaces << "Context: " << identifierToString(directive.context) << "\n";
  printParams(directive.params, level + 1);
}

void  Parser::printBlockDirective(const BlockDirective& blockDirective, size_t level)
{
  std::string spaces = makeSpaces(level);
  std::cout << "\n" << spaces << "BLOCKDIRECTIVE:\n"
    << spaces << "Name: " << identifierToString(blockDirective.name) << "\n"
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

// non-member functions
int load_configs(int argc, char* argv[])
{
  if (argc < 2)
  {
    std::cerr << "Please provide path to config file. Valid input: ./webserv <config_file>" << std::endl;
    return (EXIT_FAILURE);
  }
  if (argc > 2)
  {
    std::cerr << "Please provide exactly one paramater. Valid input: ./webserv <config_file>" << std::endl;
    return (EXIT_FAILURE);
  }
  try
  {
    Lexer lexer;
    lexer.lex(argv[1]);
    //lexer.printTokenList();
    Parser parser(lexer);
    parser.parse();
    //parser.printDetailedAST();
  }
  catch (const std::runtime_error& e)
  {
    std::cerr << e.what() << std::endl;
    return (EXIT_FAILURE);
  }
  return (EXIT_SUCCESS);
}
