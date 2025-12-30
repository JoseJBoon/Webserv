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


#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Validator.hpp"

#include <cassert>
#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>

Validator::Validator(Lexer& lexer) : lexer_(lexer)
{

}

bool Validator::ValidateAst(Node& ast)
{
  ValidateMain(ast);
  return (error_);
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

void Validator::PrintError(std::string_view errorType, std::string_view message, Node& node)
{
  //std::cout << "printing error\n";
  std::cerr << node.line << ":" << node.col << ": " << kRed_ << "error:" << kReset_ << " "
            << errorType  << ": ";
  if (!node.lexeme.empty())
  {
    std::cerr << "`" << kRed_ << node.lexeme << kReset_ << "`";
  }
  std::cerr << message;
  std::cerr << "; context: " << IdentifierToString(node.context) << "\n";
}

void Validator::Error(std::string_view error_type, std::string_view message, Node& node)
{
  PrintError(error_type, message, node);
  lexer_.SetTokenErrorTrue(node.idxTokenList);
  node.error = true;
  error_ = true;
}

//////////////////// validation logic ///////////////////
void Validator::ValidateNumHttpAndEvents(Node& main)
{
  int num_http = 0;
  int num_events = 0;
  for (auto block_dir : main.nestedBlocks)
  {
    //std::cout << IdentifierToString(block_dir.name) << "\n";
    if (block_dir.name == Identifier::Http)
    {
      if (num_http > 0)
      {
        Error("duplicate BLOCKDIRECTIVE", "", block_dir);
      }
      ++num_http;
    }
    else if (block_dir.name == Identifier::Events)
    {
      if (num_events > 0)
      {
        Error("duplicate BLOCKDIRECTIVE", "", block_dir);
      }
      ++num_events;
    }
  }
  if (num_http == 0)
  {
    Error("missing BLOCKDIRECTIVE", "`http`", main);
  }
}

void Validator::ValidateContext(Node& node)
{
  (void)node;
}

void Validator::ValidateMain(Node& main)
{
  ValidateNumHttpAndEvents(main);
  // for (auto dir : main.directives)
  // {
  //   // add legal directives if we want
  // }

}

void Validator::ValidateEvents(Node& node)
{
  (void)node;
}

void Validator::ValidateHttp(Node& node)
{
  (void)node;
}

void Validator::ValidateServer(Node& node)
{
  (void)node;
}

void Validator::ValidateLocation(Node& node)
{
  (void)node;
}

void Validator::ValidateListen(Node& node)
{
  (void)node;
}

void Validator::ValidateServer_name(Node& node)
{
  (void)node;
}

void Validator::ValidateRoot(Node& node)
{
  (void)node;
}

void Validator::ValidateTry_files(Node& node)
{
  (void)node;
}

void Validator::ValidateAlias(Node& node)
{
  (void)node;
}
