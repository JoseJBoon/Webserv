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

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Builder.hpp"

Builder::Builder(Lexer& lexer, Parser& parser)
  : lexer_(lexer)
  , parser_(parser)
  , error_(false)
  , defaultPort_(80)
{
	(void)lexer_;
  (void)parser_;
}

//////////////////// PUBLIC ////////////////////

void Builder::Build()
{
  BuildRoutes();
}

bool Builder::GetError() const
{
  return error_;
}

// CgiConfigs& Builder::GetCgiConfigs()
// {

// }

// RouteView& Builder::GetRouteView()
// {

// }

//////////////////// PRIVATE ////////////////////

void Builder::PopulateDocumentRoots()
{

}

void Builder::ExtractListen(Node& serverBlock, ServerView& serverView)
{
  std::string_view ip;
  std::string_view port;
  std::uint16_t portInt;

  for (Node& dir : serverBlock.directives)
  {
    if (dir.name == Identifier::Listen)
    {
      if (dir.params[0].lexeme[0] == '[')
      {
        ip = dir.params[0].lexeme.substr(1, dir.params[0].lexeme.find("]") - 1);
        if (dir.params[0].lexeme.find("]") + 1 == ':')
        {
          std::size_t start = dir.params[0].lexeme.find("]") + 2;
          std::size_t len = dir.params[0].lexeme.size() - start;
          port = dir.params[0].lexeme.substr(start, len);
        }
        else
        {
          portInt = defaultPort_;
        }
      }
      else if (dir.params[0].lexeme.find(".") != std::string::npos)
      {
        if (dir.params[0].lexeme.find(':') == std::string::npos)
        {
          ip = dir.params[0].lexeme.substr(0, dir.params[0].lexeme.size() - 1);
          portInt = defaultPort_;
        }
        else
        {
          std::size_t startIp = 0;
          std::size_t endIp = dir.params[0].lexeme.find(':') - 1;
          std::size_t startPorNum = endIp + 2;
          std::size_t endPortNum = dir.params[0].lexeme.size() - 1;
          ip = dir.params[0].lexeme.substr(startIp, endIp);
          port = dir.params[0].lexeme.substr(startPorNum, endPortNum);
        }
      }
      else
      {
        ip = "0.0.0.0";
        port = dir.params[0].lexeme;
      }
      std::from_chars(port.data(), port.data() + port.size(), portInt);
      serverView.IpPortList.emplace(static_cast<std::string>(ip), portInt);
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
        serverView.names.emplace_back(param.lexeme);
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
      if (!routeView.cgiConf.has_value())
      {
        routeView.cgiConf.emplace();
      }
      routeView.cgiConf->cgi = true;
      break;
    }
  }
}

void Builder::ExtractCgi_extension(Node& block, RouteView& routeView)
{
  for (Node& dir : block.directives)
  {
    if (!routeView.cgiConf.has_value())
    {
      routeView.cgiConf.emplace();
    }
    if (dir.name == Identifier::Cgi_extension)
    {
      routeView.cgiConf->cgiExePaths.insert({dir.params[0].lexeme, dir.params[1].lexeme});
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
      // std::cout << routeView.index << std::endl;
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
      if (dir.params[0].lexeme == "on")
      {
        routeView.autoindex = true;
      }
      // std::cout << routeView.autoindex << std::endl;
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
      // std::cout << "number: " << number << std::endl;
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
        routeView.errorPages.insert({code, dir.params[dir.params.size() - 1].lexeme});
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
  ExtractCgi(http, routeView);
  // ExtractCgi_root(http, routeView);

  ExtractServerData(http, serverView, routeView);
}

void Builder::ExtractServerData(Node& http, ServerView& serverView, RouteView& routeView)
{
  // server: allowed_methods, return, root, index, autoindex, client_max_body_size, error_page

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
    ExtractCgi(http, copy);
    ExtractCgi_extension(http, copy);

    ExtractLocationData(serverBlock, copy, i++);
  }
}

void Builder::ExtractLocationData(Node& server, RouteView& routeView, std::size_t i)
{
  // location: allowed_methods, return, locationPrefix, root, alias, index, autoindex, client_max_body_size, error_page
  
  for (Node& location : server.nestedBlocks)
  {
    RouteView copy = routeView;

    ExtractAllowed_methods(location, copy);
    ExtractReturn(location, copy);
    ExtractLocationPrefix(location, copy);
    ExtractRoot(location, copy);
    ExtractIndex(location, copy);
    ExtractAutoindex(location, copy);
    ExtractClientMaxBodySize(location, copy);
    ExtractError_page(location, copy);

    servers_[i].routes.emplace_back(copy);
  }
}

void Builder::BuildRoutes()
{
  ServerView serverView;
  RouteView routeView;
  ExtractHttpData(serverView, routeView);

  std::cout << "number serverViews: " << servers_.size() << "\n";

  for (ServerView& serverview : servers_)
  {
    std::cout << "number of routeViews: " << serverview.routes.size() << "\n";
  }
}

void Builder::BuildCgiConfigs()
{
  
}
