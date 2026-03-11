/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Validator.cpp                                       :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2026/02/12 10:14:00 by jstuhrin       #+#    #+#                */
/*   Updated: 2026/02/12 10:14:00 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <charconv>
#include <map>
#include <cstdint>
#include <optional>
#include <map>
#include <vector>
#include <utility>

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Builder.hpp"

Builder::Builder(Parser& parser)
  : parser_(parser)
  , defaultPort_("80") {}

//////////////////// PUBLIC ////////////////////

void Builder::Build()
{
  ServerView serverView;
  RouteView routeView;
  ExtractHttpData(serverView, routeView);
}

std::size_t Builder::GetServerCount()
{
  return servers_.size();
}

ServerView& Builder::GetServerView(std::size_t i)
{
  return servers_[i];
}

//////////////////// PRIVATE ////////////////////

void Builder::ExtractListen(Node& serverBlock, ServerView& serverView)
{
  std::string_view ip;
  std::string_view portNum;
  std::uint16_t portInt;

  for (Node& dir : serverBlock.directives)
  {
    if (dir.name == Identifier::Listen)
    {
      if (dir.params[0].lexeme[0] == '[')
      {
        std::size_t startIp = 1;
        std::size_t lenIp = dir.params[0].lexeme.find(']') - 1;
        ip = dir.params[0].lexeme.substr(startIp, lenIp);
        if (dir.params[0].lexeme[dir.params[0].lexeme.find("]") + 1] == ':')
        {
          std::size_t startPortNum = dir.params[0].lexeme.find("]") + 2;
          std::size_t lenPortNum = dir.params[0].lexeme.size() - startPortNum;
          portNum = dir.params[0].lexeme.substr(startPortNum, lenPortNum);
        }
        else
        {
          portNum = defaultPort_;
        }
      }
      else if (dir.params[0].lexeme.find(".") != std::string::npos)
      {
        if (dir.params[0].lexeme.find(':') == std::string::npos)
        {
          ip = dir.params[0].lexeme.substr(0, dir.params[0].lexeme.size());
          portNum = defaultPort_;
        }
        else
        {
          std::size_t startIp = 0;
          std::size_t lenIp = dir.params[0].lexeme.find(':');
          std::size_t startPortNum = lenIp + 1;
          std::size_t lenPortNum = dir.params[0].lexeme.size() - startPortNum;
          ip = dir.params[0].lexeme.substr(startIp, lenIp);
          portNum = dir.params[0].lexeme.substr(startPortNum, lenPortNum);
        }
      }
      else
      {
        ip = "0.0.0.0";
        portNum = dir.params[0].lexeme;
      }
      std::from_chars(portNum.data(), portNum.data() + portNum.size(), portInt);
      serverView.ipPortList.push_back({static_cast<std::string>(ip), portInt});
    }
  }
}

void Builder::ExtractServer_name(Node& serverBlock, ServerView& serverView)
{
  for (Node& dir : serverBlock.directives)
  {
    if (dir.name == Identifier::Server_name)
    {
      for (Node& param : dir.params)
      {
        serverView.hostNames.emplace_back(param.lexeme);
      }
    }
  }
}

void Builder::ExtractCgi(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Cgi)
    {
      dir.params[0].lexeme == "on" ? routeView.cgi = true : routeView.cgi = false;
      break;
    }
  }
}

void Builder::ExtractCgi_extension(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {

    if (dir.name == Identifier::Cgi_extension)
    {
      if (!routeView.cgiExePaths.has_value())
      {
        routeView.cgiExePaths.emplace();
      }
      routeView.cgiExePaths->emplace(dir.params[0].lexeme, std::filesystem::path(dir.params[1].lexeme));
    }
  }
}

void Builder::ExtractIndex(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Index)
    {
      routeView.index = dir.params[0].lexeme;
      break;
    }
  }
}

void Builder::ExtractAutoindex(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Autoindex)
    {
      dir.params[0].lexeme == "on" ? routeView.autoindex = true : routeView.autoindex = false;
      break;
    }
  }
}

void Builder::ExtractClientMaxBodySize(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Client_max_body_size)
    {
      std::string numberLexeme = dir.params[0].lexeme;
      std::size_t number{};
      std::from_chars(numberLexeme.data(), numberLexeme.data() + numberLexeme.size(), number);
      char last = numberLexeme[numberLexeme.size() - 1];
      switch (last)
      {
        case 'k':
          number *= 1024;
          break;
        case 'm':
          number *= 1024 * 1024;
          break;
        case 'g':
          number *= 1024 * 1024 * 1024;
          break;
      }
      routeView.clientMaxBody = number;
      break;
    }
  }
}

void Builder::ExtractAllowed_methods(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Allowed_methods)
    {
      routeView.allowedMask = unsigned(0);
      for (Node& param : dir.params)
      {
        if (param.lexeme == "GET")
        {
          routeView.allowedMask = routeView.allowedMask | RouteView::M_GET;
        }
        else if (param.lexeme == "POST")
        {
          routeView.allowedMask = routeView.allowedMask | RouteView::M_POST;
        }
        else if (param.lexeme == "DELETE")
        {
          routeView.allowedMask = routeView.allowedMask | RouteView::M_DELETE;
        }
      }
      break;
    }
  }
}

void Builder::ExtractReturn(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Return)
    {
      routeView.ret.emplace();
      if (std::isdigit(static_cast<unsigned char>(dir.params[0].lexeme.front())))
      {
        std::from_chars(dir.params[0].lexeme.data(), dir.params[0].lexeme.data() - dir.params[0].lexeme.size(), routeView.ret->code);
        if (dir.params.size() > 1)
        {
          routeView.ret->target = dir.params[1].lexeme;
        }
      }
      else
      {
        routeView.ret->target = dir.params[0].lexeme;
      }
      break;
    }
  }
}

void Builder::ExtractRoot(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Root)
    {
      routeView.root = dir.params[0].lexeme;
      break;
    }
  }
}

void Builder::ExtractAlias(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Alias)
    {
      if (!routeView.alias.has_value())
      {
        routeView.alias.emplace();
      }
      routeView.alias = std::filesystem::path(dir.params[0].lexeme);
      break;
    }
  }
}

void Builder::ExtractError_page(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (dir.name == Identifier::Error_page)
    {
      for (std::size_t i = 0; i < dir.params.size() - 1; ++i)
      {
        std::uint16_t code{};
        std::from_chars(dir.params[i].lexeme.data(), dir.params[i].lexeme.data() - dir.params[i].lexeme.size(), code);
        routeView.errorPages[code] = dir.params[dir.params.size() - 1].lexeme;
      }
    }
  }
}

void Builder::ExtractLocationPrefix(Node& location, RouteView& routeView)
{
  routeView.locationPrefix = location.params[0].lexeme;
}

void Builder::ExtractHttpData(ServerView& serverView, RouteView& routeView)
{
  // http: index, autoindex, client_max_body_size, 

  Node& http = parser_.GetAst().nestedBlocks[0];

  ExtractIndex(http, routeView);
  ExtractClientMaxBodySize(http, routeView);
  // ExtractClient_body_temp_path(http, routeView);
  ExtractError_page(http, routeView);
  ExtractAutoindex(http, routeView);

  ExtractServerData(http, serverView, routeView);
}

void Builder::ExtractServerData(Node& http, ServerView& serverView, RouteView& routeView)
{
  // server: allowed_methods, return, root, index, autoindex, client_max_body_size, error_page, cgi_extension

  std::size_t i = 0;
  for (Node& serverBlock : http.nestedBlocks)
  {
    ServerView serverViewCopy = serverView;

    ExtractListen(serverBlock, serverViewCopy);
    ExtractServer_name(serverBlock, serverViewCopy);

    servers_.emplace_back(serverViewCopy);
    RouteView copy = routeView;

    ExtractAllowed_methods(serverBlock, copy);
    ExtractReturn(serverBlock, copy);
    ExtractRoot(serverBlock, copy);
    ExtractIndex(serverBlock, copy);
    ExtractAutoindex(serverBlock, copy);
    ExtractClientMaxBodySize(serverBlock, copy);
    ExtractError_page(serverBlock, copy);
    ExtractCgi_extension(serverBlock, copy);

    ExtractLocationData(serverBlock, copy, i++);
  }
}

void Builder::ExtractLocationData(Node& server, RouteView& routeView, std::size_t i)
{
  // location: allowed_methods, return, locationPrefix, root, alias, index, autoindex, client_max_body_size, error_page, cgi, cgi_extension
  
  for (Node& location : server.nestedBlocks)
  {
    RouteView copy = routeView;

    ExtractAllowed_methods(location, copy);
    ExtractReturn(location, copy);
    ExtractLocationPrefix(location, copy);
    ExtractRoot(location, copy);
    ExtractAlias(location, copy);
    ExtractIndex(location, copy);
    ExtractAutoindex(location, copy);
    ExtractClientMaxBodySize(location, copy);
    ExtractError_page(location, copy);
    ExtractCgi(location, copy);
    ExtractCgi_extension(location, copy);

    servers_[i].routes.emplace_back(copy);
  }
}
