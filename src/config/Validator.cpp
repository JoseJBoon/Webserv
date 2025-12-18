/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Validator.cpp                                       :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2025/12/17 15:27:54 by jstuhrin       #+#    #+#                */
/*   Updated: 2025/12/17 15:27:55 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */


#include "Lexer.hpp"
#include "Parser.hpp"
#include "Validator.hpp"

Validator::Validator()
{

}

bool Validator::ValidateAst(Node& ast)
{
  ValidateMain(ast);
  return (error_),
}

//////////////////// PRIVATE ////////////////////
//////////////////// helper functions ////////////////////
std::string Validator::IdentifierToString(Identifier identifier)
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

void Validator::PrintError(std::string_view errorType, std::string_view message, std::string_view context)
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
  std::cerr << message;
  std::cerr << " context: " << context << "\n";
}

void Validator::Error(std::string_view error_type, std::string_view message, Node& node)
{
  PrintError(error_type, message, IdentifierToString(node.name));
  lexer_.SetTokenErrorTrue();
  node.error = true;
  error_ = true;
}

//////////////////// validation logic ///////////////////
void Validator::ValidateMain(Node& node)
{
  int num_http = 0;
  int num_events = 0;
  for (auto block_dir : node.nestedBlocks)
  {
    if (block_dir.name == Identifier::Http)
    {
      ++num_http;
      if (num_http > 1)
      {
        Error("duplicate `http`", "", node);
      }
    }
    if (block_dir.name == Identifier::Events)
    {
      ++num_events;
      if (num_events > 1)
      {
        Error("duplicate `events`", "", node);
      }
    }
  }
  if (num_http == 0)
  {
    Error("missing `http`", "", node);
  }
}

void Validator::ValidateEvents(Node& node)
{
  return (true);
}

void Validator::ValidateHttp(Node& node)
{
  return (true);
}

void Validator::ValidateServer(Node& node)
{
  return (true);
}

void Validator::ValidateLocation(Node& node)
{
  return (true);
}

void Validator::ValidateListen(Node& node)
{
  return (true);
}

void Validator::ValidateServer_name(Node& node)
{
  return (true);
}

void Validator::ValidateRoot(Node& node)
{
  return (true);
}

void Validator::ValidateTry_files(Node& node)
{
  return (true);
}

void Validator::ValidateAlias(Node& node)
{
  return (true);
}

void Validator::ValidateMain(Node& node)
{
    return (true);
}