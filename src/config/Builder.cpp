/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Builder.cpp                                         :+:    :+:           */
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
#include <cassert>
#include <charconv>
#include <cctype>
#include <string_view>
#include <sstream>

#include <iostream>

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Validator.hpp"
#include "config/Builder.hpp"

Builder::Builder( Lexer& lexer, Parser& parser, ValidatorIpPort& validatorIpPort)
  : lexer_(lexer)
  , parser_(parser)
  , validatorIpPort_(validatorIpPort)
  , error_(false)
  , defaultPort_(80)
  , defaultIp_("::")
  , defaultReturnCode_(302)
{
  ExtractHttpData();
  PopulateRouteViewMap();
  PopulateRouteViewMapIp();
}

//////////////////// PUBLIC ////////////////////

const std::vector<ServerView>&& Builder::ExtractServers() const
{
  return std::move(servers_);
}

const std::map<std::string, std::map<std::string, RouteView*>>&& Builder::ExtractRouteViewMap() const
{
  return std::move(routeViewMap_);
}

const std::map<std::pair<std::string, std::uint16_t>, std::map<std::string, std::map<std::string, RouteView*>>>&& Builder::ExtractRouteViewMapIp() const
{
  return std::move(routeViewMapIp_);
}

bool Builder::GetError() const
{
  return error_;
}

//////////////////// PRIVATE ////////////////////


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
  const std::string& lexeme = dir.params[0].lexeme;
  std::string ip;
  std::string portNum;
  std::uint16_t portInt;

  if (lexeme[0] == '[')
  {
    std::size_t startIp = 1;
    std::size_t lenIp = lexeme.find(']') - startIp;
    ip = validatorIpPort_.GetNormalizedIpv6(lexeme.substr(startIp, lenIp)).value();
    if (lexeme[lenIp + 2] == ':')
    {
      std::size_t startPortNum = lenIp + 3;
      std::size_t lenPortNum = lexeme.size() - startPortNum;
      portNum = lexeme.substr(startPortNum, lenPortNum);
      std::from_chars(portNum.data(), portNum.data() + portNum.size(), portInt);
    }
    else
    {
      portInt = defaultPort_;
    }
  }
  else if (lexeme.find('.') != std::string::npos)
  {
    if (lexeme.find(':') == std::string::npos)
    {
      ip = lexeme.substr(0, lexeme.size());
      portInt = defaultPort_;
    }
    else
    {
      std::size_t startIp = 0;
      std::size_t lenIp = lexeme.find(':');
      std::size_t startPortNum = lenIp + 1;
      std::size_t lenPortNum = lexeme.size() - startPortNum;
      ip = lexeme.substr(startIp, lenIp);
      portNum = lexeme.substr(startPortNum, lenPortNum);
      std::from_chars(portNum.data(), portNum.data() + portNum.size(), portInt);
    }
  }
  else
  {
    ip = defaultIp_;
    portNum = lexeme;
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
  const std::string& numberLexeme = dir.params[0].lexeme;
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
  routeView.returnRule.emplace(RouteView::ReturnRule{});
  if (std::isdigit(static_cast<unsigned char>(dir.params[0].lexeme.front())))
  {
    std::from_chars(dir.params[0].lexeme.data(), dir.params[0].lexeme.data() + dir.params[0].lexeme.size(), routeView.returnRule->code);
    if (dir.params.size() > 1)
    {
      routeView.returnRule->target = dir.params[1].lexeme;
    }
  }
  else
  {
    routeView.returnRule->code = defaultReturnCode_;
    routeView.returnRule->target = dir.params[0].lexeme;
  }
}

void Builder::ExtractRoot(const Node& dir, RouteView& routeView)
{
  routeView.root = dir.params[0].lexeme;
}

void Builder::ExtractAlias(const Node& dir, RouteView& routeView)
{
  routeView.alias.emplace(std::filesystem::path(dir.params[0].lexeme));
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

void Builder::ExtractHttpData()
{
  RouteView routeView;
  std::cout << "ExtractHttpData made one RouteView\n";
  Node& http = parser_.GetAst().nestedBlocks[0];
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
        assert(false && "invalid directive in http block");
        __builtin_unreachable();
    }
  }
  ExtractServerData(http, routeView);
}

void Builder::ExtractServerDirectives(Node& server, ServerView& serverView, RouteView& routeView)
{
    for (Node& dir : server.directives)
    {
      switch (dir.name)
      {
        case Identifier::Listen:
          ExtractListen(dir, serverView);
          break;
        case Identifier::Server_name:
          ExtractServer_name(dir, serverView);
          break;
        case Identifier::Allowed_methods:
          ExtractAllowed_methods(dir, routeView);
          break;
        case Identifier::Return:
          ExtractReturn(dir, routeView);
          break;
        case Identifier::Root:
          ExtractRoot(dir, routeView);
          break;
        case Identifier::Index:
          ExtractIndex(dir, routeView);
          break;
        case Identifier::Autoindex:
          ExtractAutoindex(dir, routeView);
          break;
        case Identifier::Client_max_body_size:
          ExtractClientMaxBodySize(dir, routeView);
          break;
        case Identifier::Error_page:
          ExtractError_page(dir, routeView);
          break;
        case Identifier::Cgi_extension:
          ExtractCgi_extension(dir, routeView);
          break;
        default:
          assert(false && "invalid directive in server block");
          __builtin_unreachable();
      }
    }
}

void Builder::ExtractServerData(Node& http, RouteView& routeView)
{
  std::size_t i = 0;
  std::size_t current = 0;
  std::size_t last = http.nestedBlocks.size() - 1;
  for (Node& server : http.nestedBlocks)
  {
    ServerView serverView;
    std::cout << "ExtractServerData made one ServerView\n";
    if (current == last)
    {
      ExtractServerDirectives(server, serverView, routeView);
      SetServerViewDefaults(serverView);
      servers_.emplace_back(serverView);
      ExtractLocationData(server, routeView, i++);
    }
    else
    {
      RouteView routeViewCopy(routeView);
      std::cout << "ExtractServerData made one routeViewCopy\n";
      ExtractServerDirectives(server, serverView, routeViewCopy);
      SetServerViewDefaults(serverView);
      servers_.emplace_back(serverView);
      ExtractLocationData(server, routeViewCopy, i++);
    }
  }
}

void Builder::ExtractLocationDirectives(const Node& location, RouteView& routeView)
{
  for (const Node& dir : location.directives)
  {
    switch (dir.name)
    {
      case Identifier::Allowed_methods:
        ExtractAllowed_methods(dir, routeView);
        break;
      case Identifier::Return:
        ExtractReturn(dir, routeView);
        break;
      case Identifier::Root:
        ExtractRoot(dir, routeView);
        break;
      case Identifier::Alias:
        ExtractAlias(dir, routeView);
        break;
      case Identifier::Index:
        ExtractIndex(dir, routeView);
        break;
      case Identifier::Autoindex:
        ExtractAutoindex(dir, routeView);
        break;
      case Identifier::Client_max_body_size:
        ExtractClientMaxBodySize(dir, routeView);
        break;
      case Identifier::Error_page:
        ExtractError_page(dir, routeView);
        break;
      case Identifier::Cgi:
        ExtractCgi(dir, routeView);
        break;
      case Identifier::Cgi_extension:
        ExtractCgi_extension(dir, routeView);
        break;
      default:
          assert(false && "invalid directive in location block");
        __builtin_unreachable();
    }
  }
}

void Builder::ExtractLocationData(const Node& server, RouteView& routeView, std::size_t i)
{
  if (server.nestedBlocks.empty())
  {
    servers_[i].routes.emplace_back(routeView);
    return;
  }
  std::size_t current = 0;
  std::size_t last = server.nestedBlocks.size() - 1;
  for (const Node& location : server.nestedBlocks)
  {
    if (current == last)
    {
      ExtractLocationPrefix(location, routeView);
      ExtractLocationDirectives(location, routeView);
      servers_[i].routes.emplace_back(routeView);
    }
    else
    {
      RouteView routeViewCopy(routeView);
      std::cout << "ExtractLocationData made one routeViewCopy\n";
      ExtractLocationPrefix(location, routeViewCopy);
      ExtractLocationDirectives(location, routeViewCopy);
      servers_[i].routes.emplace_back(routeViewCopy);
    }
    ++current;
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
