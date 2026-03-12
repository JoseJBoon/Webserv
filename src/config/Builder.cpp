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

#include <cstdint>
#include <string>
#include <filesystem>
#include <map>
#include <vector>
#include <utility>

#include <cstdint>
#include <charconv>
#include <cctype>
#include <string_view>

#include <iostream>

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
  PopulateRouteViewMap();
  // PrintRouteViewMap();
}

std::size_t Builder::GetServerCount() const
{
  return servers_.size();
}

const ServerView& Builder::GetServerView(std::size_t i) const
{
  return servers_[i];
}

const RouteView* Builder::GetRouteView(const std::string& hostName, const std::string& locationPrefix) const
{
  if (routeViewMap_.count(hostName) == 0)
  {
    return nullptr;
  }
  std::size_t longestMatch = 0;
  RouteView* routeView = nullptr;
  for (auto it = routeViewMap_.at(hostName).begin(); it != routeViewMap_.at(hostName).end(); ++it)
  {
    std::size_t currentMatch = CommonPrefixLen(locationPrefix, it->first);
    if (currentMatch > longestMatch)
    {
      routeView = it->second;
      longestMatch = currentMatch;
    }
  }
  return routeView;
}

//////////////////// PRIVATE ////////////////////

std::size_t Builder::CommonPrefixLen(const std::string& locationPrefix, const std::string& locationPrefixRouteView) const
{
  if (locationPrefixRouteView.size() > locationPrefix.size())
  {
    return 0;
  }
  if (locationPrefix.substr(0, locationPrefixRouteView.size()) != locationPrefixRouteView)
  {
    return 0;
  }
  char firstAfterPrefix = locationPrefix[locationPrefixRouteView.size()];
  if (firstAfterPrefix != '/' && firstAfterPrefix != '\0' && locationPrefixRouteView.back() != '/')
  {
    return 0;
  }
  return locationPrefixRouteView.size();
}

void Builder::PopulateRouteViewMap()
{
  for (ServerView& serverView : servers_)
  {
    for (std::string& hostName : serverView.hostNames)
    {
      for (RouteView& routeView : serverView.routes)
      {
        routeViewMap_[hostName].emplace(routeView.locationPrefix, &routeView);
      }
    }
  }
}

void Builder::PrintRouteViewMap() const
{
  for (auto outer = routeViewMap_.begin(); outer != routeViewMap_.end(); ++outer)
  {
    std::cout << outer->first << "\n";
    for (auto inner = outer->second.begin(); inner != outer->second.end(); ++inner)
    {
      std::cout << "    " << inner->first << "\n        " << inner->second << "\n";
    }
  }
}

void Builder::ExtractListen(const Node& dir, ServerView& serverView)
{
  std::string_view ip;
  std::string_view portNum;
  std::uint16_t portInt;

  if (dir.params[0].lexeme[0] == '[')
  {
    std::size_t startIp = 1;
    std::size_t lenIp = dir.params[0].lexeme.find(']') - startIp;
    ip = dir.params[0].lexeme.substr(startIp, lenIp);
    if (dir.params[0].lexeme[lenIp + 2] == ':')
    {
      std::size_t startPortNum = lenIp + 3;
      std::size_t lenPortNum = dir.params[0].lexeme.size() - startPortNum;
      portNum = dir.params[0].lexeme.substr(startPortNum, lenPortNum);
    }
    else
    {
      portNum = defaultPort_;
    }
  }
  else if (dir.params[0].lexeme.find('.') != std::string::npos)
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

void Builder::ExtractServer_name(const Node& dir, ServerView& serverView)
{
  for (const Node& param : dir.params)
  {
    serverView.hostNames.emplace_back(param.lexeme);
  }
}

void Builder::ExtractCgi(const Node& dir, RouteView& routeView)
{
  dir.params[0].lexeme == "on" ? routeView.cgi = true : routeView.cgi = false;
}

void Builder::ExtractCgi_extension(const Node& dir, RouteView& routeView)
{
  if (!routeView.cgiExePaths.has_value())
  {
    routeView.cgiExePaths.emplace();
  }
  routeView.cgiExePaths->emplace(dir.params[0].lexeme, std::filesystem::path(dir.params[1].lexeme));
}

void Builder::ExtractIndex(const Node& dir, RouteView& routeView)
{
  routeView.index = dir.params[0].lexeme;
}

void Builder::ExtractAutoindex(const Node& dir, RouteView& routeView)
{
  dir.params[0].lexeme == "on" ? routeView.autoindex = true : routeView.autoindex = false;
}

void Builder::ExtractClientMaxBodySize(const Node& dir, RouteView& routeView)
{
  std::string numberLexeme = dir.params[0].lexeme;
  std::size_t number{};
  std::from_chars(numberLexeme.data(), numberLexeme.data() + numberLexeme.size(), number);
  char last = std::tolower(numberLexeme.back());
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
}

void Builder::ExtractAllowed_methods(const Node& dir, RouteView& routeView)
{
  routeView.allowedMask = 0;
  for (const Node& param : dir.params)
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
}

void Builder::ExtractReturn(const Node& dir, RouteView& routeView)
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
}

void Builder::ExtractRoot(const Node& dir, RouteView& routeView)
{
  routeView.root = dir.params[0].lexeme;
}

void Builder::ExtractAlias(const Node& dir, RouteView& routeView)
{
  if (!routeView.alias.has_value())
  {
    routeView.alias.emplace();
  }
  routeView.alias = std::filesystem::path(dir.params[0].lexeme);
}

void Builder::ExtractError_page(const Node& dir, RouteView& routeView)
{
  for (std::size_t i = 0; i < dir.params.size() - 1; ++i)
  {
    std::uint16_t code{};
    std::from_chars(dir.params[i].lexeme.data(), dir.params[i].lexeme.data() - dir.params[i].lexeme.size(), code);
    routeView.errorPages[code] = dir.params[dir.params.size() - 1].lexeme;
  }
}

void Builder::ExtractLocationPrefix(const Node& location, RouteView& routeView)
{
  routeView.locationPrefix = location.params[0].lexeme;
}

void Builder::ExtractHttpData(ServerView& serverView, RouteView& routeView)
{
  Node& http = parser_.GetAst().nestedBlocks[0];
  for (const Node& dir : http.directives)
  {
    switch (dir.name)
    {
    case Identifier::Index:
      ExtractIndex(dir, routeView);
      break;
    case Identifier::Client_max_body_size:
      ExtractClientMaxBodySize(dir, routeView);
      break;
    case Identifier::Error_page:
      ExtractError_page(dir, routeView);
      break;
    case Identifier::Autoindex:
      ExtractAutoindex(dir, routeView);
      break;
    default:
      break;
    }
  }
  ExtractServerData(http, serverView, routeView);
}

void Builder::ExtractServerData(const Node& http, ServerView& serverView, RouteView& routeView)
{
  std::size_t i = 0;
  for (const Node& server : http.nestedBlocks)
  {
    ServerView serverViewCopy = serverView;
    for (const Node& dir : server.directives)
    {
      switch (dir.name)
      {
        case Identifier::Listen:
          ExtractListen(dir, serverViewCopy);
          break;
        case Identifier::Server_name:
          ExtractServer_name(dir, serverViewCopy);
          break;
        default:
          break;
      }
    }

    servers_.emplace_back(serverViewCopy);
    RouteView copy = routeView;

    for (const Node& dir : server.directives)
    {
      switch (dir.name)
      {
        case Identifier::Allowed_methods:
          ExtractAllowed_methods(dir, copy);
          break;
        case Identifier::Return:
          ExtractReturn(dir, copy);
          break;
        case Identifier::Root:
          ExtractRoot(dir, copy);
          break;
        case Identifier::Index:
          ExtractIndex(dir, copy);
          break;
        case Identifier::Autoindex:
          ExtractAutoindex(dir, copy);
          break;
        case Identifier::Client_max_body_size:
          ExtractClientMaxBodySize(dir, copy);
          break;
        case Identifier::Error_page:
          ExtractError_page(dir, copy);
          break;
        case Identifier::Cgi_extension:
          ExtractCgi_extension(dir, copy);
          break;
        default:
          break;
      }
    }
    ExtractLocationData(server, copy, i++);
  }
}

void Builder::ExtractLocationData(const Node& server, RouteView& routeView, std::size_t i)
{
  for (const Node& location : server.nestedBlocks)
  {
    RouteView copy = routeView;
    ExtractLocationPrefix(location, copy);
    for (const Node& dir : location.directives)
    {
      switch (dir.name)
      {
        case Identifier::Allowed_methods:
          ExtractAllowed_methods(dir, copy);
          break;
        case Identifier::Return:
          ExtractReturn(dir, copy);
          break;
        case Identifier::Root:
          ExtractRoot(dir, copy);
          break;
        case Identifier::Alias:
          ExtractAlias(dir, copy);
          break;
        case Identifier::Index:
          ExtractIndex(dir, copy);
          break;
        case Identifier::Autoindex:
          ExtractAutoindex(dir, copy);
          break;
        case Identifier::Client_max_body_size:
          ExtractClientMaxBodySize(dir, copy);
          break;
        case Identifier::Error_page:
          ExtractError_page(dir, copy);
          break;
        case Identifier::Cgi:
          ExtractCgi(dir, copy);
          break;
        case Identifier::Cgi_extension:
          ExtractCgi_extension(dir, copy);
          break;
        default:
          break;
      }
    }
    servers_[i].routes.emplace_back(copy);
  }
}
