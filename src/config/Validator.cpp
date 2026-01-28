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
  //ast.directives[0].name = Identifier::Location;
  ValidateBlock(ast);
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
    case Identifier::Client_max_body_size:
      return ("client_max_body_size");
    case Identifier::Error_page:
      return ("error_page");
    case Identifier::Allowed_methods:
      return ("allowed_methods");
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
  std::cerr << node.line << ":" << node.col << ": " << kRed_ << "error:" << kReset_ << " "
            << errorType  << ": ";
  if (!node.lexeme.empty())
  {
    std::cerr << "`" << kRed_ << node.lexeme << kReset_ << "`";
  }
  std::cerr << message;
  std::cerr << " context: " << IdentifierToString(node.context) << "\n";
}

void Validator::Error(std::string_view error_type, std::string_view message, Node& node)
{
  PrintError(error_type, message, node);
  if (node.idxTokenList != -1)
  {
    lexer_.SetTokenErrorTrue(node.idxTokenList);
  }
  node.error = true;
  error_ = true;
}

//////////////////// validation logic ///////////////////
void Validator::ValidateNumHttpAndEvents(Node& main)
{
  int num_http = 0;
  int num_events = 0;
  for (auto& block_dir : main.nestedBlocks)
  {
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

void Validator::ValidateMain(Node& main)
{
  ValidateNumHttpAndEvents(main);
  for (auto& dir : main.directives)
  {
    // Add legal dirs if we want to
    Error("invalid context", "", dir);
  }
  for (auto& block : main.nestedBlocks)
  {
    switch (block.name)
    {
    case Identifier::Events:
      ValidateEvents(block);
      break;
    case Identifier::Http:
      ValidateHttp(block);
      break;
    default:
      Error("invalid context", "", block);
    }
  }
}

void Validator::ValidateEvents(Node& events)
{
  for (auto& dir : events.directives)
  {
    (void)dir;
  }
  for (auto& block : events.nestedBlocks)
  {
    Error("invalid context", "", block);
  }
}

void Validator::ValidateHttp(Node& http)
{
  for (auto& dir : http.directives)
  {
    (void)dir;
  }
  for (auto& block : http.nestedBlocks)
  {
    switch (block.name)
    {
    case Identifier::Server:
      ValidateServer(block);
      break;
    case Identifier::Location:
      ValidateLocation(block);
      break;
    default:
      Error("invalid context", "", block);
    }
  }
}

void Validator::ValidateServer(Node& server)
{
  for (auto& dir : server.directives)
  {
    switch (dir.name)
    {
    case Identifier::Listen:
      ValidateListen(dir);
      break;
    case Identifier::Server_name:
      ValidateServer_name(dir);
      break;
    case Identifier::Root:
      ValidateRoot(dir);
      break;
    case Identifier::Try_files:
      ValidateTry_files(dir);
      break;
    case Identifier::Client_max_body_size:
      ValidateClient_max_body_size(dir);
      break;
    case Identifier::Error_page:
      ValidateError_page(dir);
      break;
    default:
      Error("invalid context", "", dir);
    }
  }
  for (auto& block : server.nestedBlocks)
  {
    switch (block.name)
    {
    case Identifier::Location:
      ValidateLocation(block);
      break;
    default:
      Error("invalid context", "", block);
    }
  }
}

void Validator::ValidateLocation(Node& location)
{
  for (auto& dir : location.directives)
  {
    switch (dir.name)
    {
    case Identifier::Root:
      ValidateRoot(dir);
      break;
    case Identifier::Try_files:
      ValidateTry_files(dir);
      break;
    case Identifier::Alias:
      ValidateAlias(dir);
      break;
    case Identifier::Client_max_body_size:
      ValidateClient_max_body_size(dir);
      break;
    case Identifier::Error_page:
      ValidateError_page(dir);
      break;
    default:
      Error("invalid context", "", dir);
    }
  }
  for (auto& block : location.nestedBlocks)
  {
    Error("invalid context", "", block);
  }

}

void Validator::ValidateContextDirs(Node& block)
{
  for (auto& dir : block.directives)
  {
    if (!valid_dirs_.at(block.name).count(dir.name))
    {
      Error("invalid context", "", dir);
    }
  }
}

void Validator::ValidateContextBlocks(Node& block)
{
  for (auto& nestedBlock : block.nestedBlocks)
  {
    if (!valid_blocks_.at(block.name).count(nestedBlock.name))
    {
      Error("invalid context", "", nestedBlock);
    }
  }
}

void Validator::ValidateNumDirs(Node& node)
{
  (void)node;
}

void Validator::ValidateNumBlocks(Node& node)
{
  (void)node;
}

void Validator::ValidateNestedDirs(Node& node)
{
  for (auto& dir : node.directives)
  {
    switch (dir.name)
    {
    case Identifier::Listen:
      ValidateListen(dir);
      break;
    case Identifier::Server_name:
      ValidateServer_name(dir);
      break;
    case Identifier::Root:
      ValidateRoot(dir);
      break;
    case Identifier::Index:
      ValidateIndex(dir);
      break;
    case Identifier::Try_files:
      ValidateTry_files(dir);
      break;
    case Identifier::Alias:
      ValidateAlias(dir);
      break;
    case Identifier::Client_max_body_size:
      ValidateClient_max_body_size(dir);
      break;
    case Identifier::Error_page:
      ValidateError_page(dir);
      break;
    case Identifier::Allowed_methods:
      ValidateAllowed_methods(dir);
      break;
    default:
      break;
    }
  }
}

void Validator::ValidateNestedBlocks(Node& node)
{
  for (auto& block : node.nestedBlocks)
  {
    if (block.name == Identifier::Events || block.name == Identifier::Http
      || block.name == Identifier::Server || block.name == Identifier::Location)
    {
      ValidateBlock(block);
    }
  }
}

void Validator::ValidateBlock(Node& node)
{
  ValidateContextDirs(node);
  ValidateNumDirs(node);
  ValidateNestedDirs(node);
  ValidateContextBlocks(node);
  ValidateNumBlocks(node);
  ValidateNestedBlocks(node);
}

void Validator::ValidateListen(Node& node)
{
  /*
  Syntax: listen address[:port] [default_server] [ssl] [http2 | quic] [proxy_protocol] [setfib=number] [fastopen=number] [backlog=number] [rcvbuf=size] [sndbuf=size] [accept_filter=filter] [deferred] [bind] [ipv6only=on|off] [reuseport] [so_keepalive=on|off|[keepidle]:[keepintvl]:[keepcnt]];
  listen port [default_server] [ssl] [http2 | quic] [proxy_protocol] [setfib=number] [fastopen=number] [backlog=number] [rcvbuf=size] [sndbuf=size] [accept_filter=filter] [deferred] [bind] [ipv6only=on|off] [reuseport] [so_keepalive=on|off|[keepidle]:[keepintvl]:[keepcnt]];
  listen unix:path [default_server] [ssl] [http2 | quic] [proxy_protocol] [backlog=number] [rcvbuf=size] [sndbuf=size] [accept_filter=filter] [deferred] [bind] [so_keepalive=on|off|[keepidle]:[keepintvl]:[keepcnt]];
  Default:  listen *:80 | *:8000;
  Context:  server
  listen 127.0.0.1:8000;
  listen 127.0.0.1;
  listen 8000;
  listen *:8000;
  listen localhost:8000;
  */

  (void)node;
}

void Validator::ValidateServer_name(Node& node)
{
  /*
  Syntax:   server_name name ...;
  Default:  server_name "";
  Context:  server
  */
  if (node.params.empty())
  {
    Error("missing token", "valid input: `server_name name ...;`", node);
  }
  // for (auto& param : node.params)
  // {
  //   if (param.name != Identifier::String)
  //   {
  //     Error("invalid context", "", param);
  //   }
  // }
}

void Validator::ValidateRoot(Node& node)
{
  /*
  Syntax:   root path;
  Default:  root html;
  Context:  http, server, location, if in location
  */
  if (node.params.empty())
  {
    Error("missing token", "valid input: `root path;`", node);
  }
  for (size_t i = 0; i < node.params.size(); ++i)
  {
    // if (node.params[i].name != Identifier::String)
    // {
    //   Error("invalid token", "valid input: `root path;`", node.params[i]);
    // }
    if (i > 1)
    {
      Error("invalid token", "valid input: `root path;`", node.params[i]);
    }
  }
}

void Validator::ValidateIndex(Node& node)
{
  /*
  Syntax:   index file ...;
  Default:  index index.html;
  Context:  http, server, location
  */
  (void)node;
}

void Validator::ValidateTry_files(Node& node)
{
  /*
  Syntax:   try_files file ... uri;
            try_files file ... =code;
  Default:  —
  Context:  server, location
  */
  (void)node;
}

void Validator::ValidateAlias(Node& node)
{
  /*
  Syntax: alias path;
  Default:  —
  Context:  location
  */
  if (node.params.empty())
  {
    Error("missing token", "valid input: `alias path;`", node);
  }
  for (size_t i = 0; i < node.params.size(); ++i)
  {
    // if (node.params[i].name != Identifier::String)
    // {
    //   Error("invalid token", "valid input: `alias path;`", node.params[i]);
    // }
    if (i > 1)
    {
      Error("invalid token", "valid input: `alias path;`", node.params[i]);
    }
  }
}

void Validator::ValidateClient_max_body_size(Node& node)
{
  /*
  Syntax:   client_max_body_size size;
  Default:  client_max_body_size 1m;
  Context:  http, server, location
  */
  if (node.params.empty())
  {
    Error("missing parameter", "valid input: `client_max_body_size size;`", node);
  }
  for (size_t i = 0; i < node.params.size(); ++i)
  {
    // if (node.params[i].name != Identifier::Number)
    // {
    //   Error("invalid token", "valid input: `client_max_body_size size;`", node.params[i]);
    // }
    if (i > 1)
    {
      Error("invalid token", "valid input: `client_max_body_size size;`", node.params[i]);
    }
  }
}

void Validator::ValidateError_page(Node& node)
{
  /*
  Syntax: error_page code ... [=[response]] uri;
  Default:  —
  Context:  http, server, location, if in location
  */
  (void)node;
}

void Validator::ValidateAllowed_methods(Node& node)
{
  (void)node;
}