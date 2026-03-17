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
#include <sstream>

#include <iostream>

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Validator.hpp"
#include "config/Builder.hpp"

Builder::Builder( Lexer& lexer, Parser& parser, Validator& validator)
  : lexer_(lexer)
  , parser_(parser)
  , validator_(validator)
  , error_(false)
  , defaultPort_(80)
  , defaultIp_("0:0:0:0:0:0:0:0")
  , defaultReturnCode_(302)
  {}

//////////////////// PUBLIC ////////////////////

void Builder::Build()
{
  ServerView serverView;
  RouteView routeView;
  Node& http = parser_.GetAst().nestedBlocks[0];
  ExtractHttpData(http, serverView, routeView);
  PopulateRouteViewMap();
  PopulateRouteViewMapIp();
}

std::size_t Builder::GetServerCount() const
{
  return servers_.size();
}

const ServerView& Builder::GetServerView(std::size_t i) const
{
  return servers_[i];
}

const RouteView* Builder::GetRouteView(const std::string& hostName, const std::string& targetPath) const
{
  if (routeViewMap_.count(hostName) == 0)
  {
    return nullptr;
  }
  std::size_t longestMatch = 0;
  RouteView* routeView = nullptr;
  for (auto it = routeViewMap_.at(hostName).begin(); it != routeViewMap_.at(hostName).end(); ++it)
  {
    std::size_t currentMatch = GetLenMatch(targetPath, it->first);
    if (currentMatch > longestMatch)
    {
      routeView = it->second;
      longestMatch = currentMatch;
    }
  }
  return routeView;
}

const RouteView* Builder::GetRouteView(const std::string& ip, const uint16_t port, const std::string& hostName, const std::string& targetPath) const
{
  if (routeViewMapIp_.count({ip, port}) == 0)
  {
    return nullptr;
  }
  for (auto it = routeViewMapIp_.at({ip, port}).begin(); it != routeViewMapIp_.at({ip, port}).end(); ++it)
  {
    if (it->first == hostName)
    {
      return GetRouteView(hostName, targetPath);
    }
  }
  return nullptr;
}

bool Builder::GetError() const
{
  return error_;
}

//////////////////// PRIVATE ////////////////////

std::size_t Builder::GetLenMatch(const std::string& targetPath, const std::string& locationPrefix) const
{
  if (locationPrefix.size() > targetPath.size())
  {
    return 0;
  }
  if (targetPath.substr(0, locationPrefix.size()) != locationPrefix)
  {
    return 0;
  }
  if (locationPrefix.back() == '/' && targetPath[locationPrefix.size() - 1] == '/')
  {
    return locationPrefix.size();
  }
  if (targetPath[locationPrefix.size()] != '/' && targetPath[locationPrefix.size()] != '\0')
  {
    return 0;
  }
  return locationPrefix.size();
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

void Builder::PopulateRouteViewMapIp()
{
  for (ServerView& serverView : servers_)
  {
    for (std::pair<std::string, std::uint16_t>& ipPort : serverView.ipPortList)
    {
      for (std::string& hostName : serverView.hostNames)
      {
        for (RouteView& routeView : serverView.routes)
        {
          routeViewMapIp_[ipPort][hostName].emplace(routeView.locationPrefix, &routeView);
        }
      }
    }
  }
}

void Builder::Error(Node& dir, std::string_view errorType, std::string_view message)
{
  std::stringstream ss;

  ss << lexer_.GetLine(dir.params[0].idxTokenListStart) << ":" << lexer_.GetCol(dir.params[0].idxTokenListStart) << ": " << kRed_ << "error:"
    << kReset_ << " " << errorType << ": " << "`" << kRed_ << dir.params[0].lexeme << kReset_ << "`" << message << "\n";
  lexer_.SetTokenErrorMessage(dir.params[0].idxTokenListStart, ss.str());
  lexer_.SetTokenErrorTrue(dir.params[0].idxTokenListStart);
  dir.error = true;
  error_ = true;
}

void Builder::ValidateIpPortDuplicate(Node& dir, const std::string& ip, const std::uint16_t port, const ServerView& currentServerView)
{
  for (const ServerView& serverView : servers_)
  {
    for (const std::pair<std::string, std::uint16_t>& ipPort : serverView.ipPortList)
    {
      if (ipPort.first == ip && ipPort.second == port)
      {
        Error(dir, "unexpected token", " identical IP-port pair in different servers");
      }
    }
  }
  for (const std::pair<std::string, std::uint16_t>& ipPort : currentServerView.ipPortList)
  {
    if (ipPort.first == ip && ipPort.second == port)
    {
      Error(dir, "unexpected token", " duplicate IP-port pair in server");
    }
  }
}

void Builder::ExtractListen(Node& dir, ServerView& serverView)
{
  std::string ip;
  std::string portNum;
  std::uint16_t portInt;

  if (dir.params[0].lexeme[0] == '[')
  {
    std::size_t startIp = 1;
    std::size_t lenIp = dir.params[0].lexeme.find(']') - startIp;
    // std::cout << "ipv6: " << dir.params[0].lexeme.substr(startIp, lenIp) << "\n";
    ip = validator_.GetNormalizedIpv6(dir.params[0].lexeme.substr(startIp, lenIp)).value();
    // std::cout << "normalized ipv6: " << ip << "\n";
    if (dir.params[0].lexeme[lenIp + 2] == ':')
    {
      std::size_t startPortNum = lenIp + 3;
      std::size_t lenPortNum = dir.params[0].lexeme.size() - startPortNum;
      portNum = dir.params[0].lexeme.substr(startPortNum, lenPortNum);
      std::from_chars(portNum.data(), portNum.data() + portNum.size(), portInt);
    }
    else
    {
      portInt = defaultPort_;
    }
  }
  else if (dir.params[0].lexeme.find('.') != std::string::npos)
  {
    if (dir.params[0].lexeme.find(':') == std::string::npos)
    {
      ip = dir.params[0].lexeme.substr(0, dir.params[0].lexeme.size());
      portInt = defaultPort_;
    }
    else
    {
      std::size_t startIp = 0;
      std::size_t lenIp = dir.params[0].lexeme.find(':');
      std::size_t startPortNum = lenIp + 1;
      std::size_t lenPortNum = dir.params[0].lexeme.size() - startPortNum;
      ip = dir.params[0].lexeme.substr(startIp, lenIp);
      portNum = dir.params[0].lexeme.substr(startPortNum, lenPortNum);
      std::from_chars(portNum.data(), portNum.data() + portNum.size(), portInt);
    }
  }
  else
  {
    ip = defaultIp_;
    portNum = dir.params[0].lexeme;
    std::from_chars(portNum.data(), portNum.data() + portNum.size(), portInt);
  }
  ValidateIpPortDuplicate(dir, ip, portInt, serverView);
  serverView.ipPortList.emplace_back(ip, portInt);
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
  routeView.cgiExePaths->insert_or_assign(dir.params[0].lexeme, std::filesystem::path(dir.params[1].lexeme));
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
  routeView.allowedMask = RouteView::MethodMask::None;
  for (const Node& param : dir.params)
  {
    if (param.lexeme == "GET")
    {
      routeView.allowedMask = routeView.allowedMask | RouteView::MethodMask::Get;
    }
    else if (param.lexeme == "POST")
    {
      routeView.allowedMask = routeView.allowedMask | RouteView::MethodMask::Post;
    }
    else if (param.lexeme == "DELETE")
    {
      routeView.allowedMask = routeView.allowedMask | RouteView::MethodMask::Delete;
    }
  }
}

void Builder::ExtractReturn(const Node& dir, RouteView& routeView)
{
  routeView.ret.emplace(RouteView::ReturnRule{});
  if (std::isdigit(static_cast<unsigned char>(dir.params[0].lexeme.front())))
  {
    std::from_chars(dir.params[0].lexeme.data(), dir.params[0].lexeme.data() + dir.params[0].lexeme.size(), routeView.ret->code);
    if (dir.params.size() > 1)
    {
      routeView.ret->target = dir.params[1].lexeme;
    }
  }
  else
  {
    routeView.ret->code = defaultReturnCode_;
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

void Builder::ExtractHttpData(Node& http, ServerView& serverView, RouteView& routeView)
{
  for (Node& dir : http.directives)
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

void Builder::ExtractServerData(Node& http, ServerView& serverView, RouteView& routeView)
{
  std::size_t i = 0;
  for (Node& server : http.nestedBlocks)
  {
    ServerView serverViewCopy(serverView);
    for (Node& dir : server.directives)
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
    SetServerViewDefaults(serverViewCopy);
    servers_.emplace_back(serverViewCopy);
    RouteView routeViewCopy(routeView);
    for (const Node& dir : server.directives)
    {
      switch (dir.name)
      {
        case Identifier::Allowed_methods:
          ExtractAllowed_methods(dir, routeViewCopy);
          break;
        case Identifier::Return:
          ExtractReturn(dir, routeViewCopy);
          break;
        case Identifier::Root:
          ExtractRoot(dir, routeViewCopy);
          break;
        case Identifier::Index:
          ExtractIndex(dir, routeViewCopy);
          break;
        case Identifier::Autoindex:
          ExtractAutoindex(dir, routeViewCopy);
          break;
        case Identifier::Client_max_body_size:
          ExtractClientMaxBodySize(dir, routeViewCopy);
          break;
        case Identifier::Error_page:
          ExtractError_page(dir, routeViewCopy);
          break;
        case Identifier::Cgi_extension:
          ExtractCgi_extension(dir, routeViewCopy);
          break;
        default:
          break;
      }
    }
    ExtractLocationData(server, routeViewCopy, i++);
  }
}

void Builder::ExtractLocationData(const Node& server, RouteView& routeView, std::size_t i)
{
  if (server.nestedBlocks.empty())
  {
    servers_[i].routes.emplace_back(routeView);
    return;
  }
  for (const Node& location : server.nestedBlocks)
  {
    RouteView copy(routeView);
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

void Builder::SetServerViewDefaults(ServerView& serverView)
{
  if (serverView.hostNames.empty())
  {
    serverView.hostNames.emplace_back("");
  }
  if (serverView.ipPortList.empty())
  {
    serverView.ipPortList.emplace_back(defaultIp_, defaultPort_);
  }
}
