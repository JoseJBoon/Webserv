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

#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Builder.hpp"

Builder::Builder(Lexer& lexer, Parser& parser)
  : lexer_(lexer)
  , parser_(parser)
  , error_(false)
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

Node& Builder::GetHttpNode()
{
  Node& node = parser_.GetAst();
  std::size_t i = 0;
  while (node.nestedBlocks[i].name != Identifier::Http)
  {
    ++i;
  }
  return node.nestedBlocks[i];
}

std::string Builder::GetIndex(Node& node)
{
  for (Node& dir : node.directives)
  {
    if (dir.name == Identifier::Index)
    {
      return dir.lexeme;
    }
  }
  return "index.html";
}

bool Builder::GetAutoindex(Node& node)
{
  for (Node& dir : node.directives)
  {
    if (dir.name == Identifier::Autoindex)
    {
      if (dir.lexeme == "on")
      {
        return true;
      }
      return false;
    }
  }
  return false;
}

std::size_t Builder::GetClientMaxBody(Node& node)
{
  for (Node& dir : node.directives)
  {
    if (dir.name == Identifier::Client_max_body_size)
    {
      return 1000000;
    }
  }
  return 1000000;
}

void Builder::ExtractHttpData(RouteView& routeView)
{
  // http: index, autoindex, client_max_body_size, 

  Node& http = GetHttpNode();

  routeView.index = GetIndex(http);
  routeView.autoindex = GetAutoindex(http);
  routeView.clientMaxBody = GetClientMaxBody(http);

  ExtractServerData(routeView);
  (void)routeView;
}

void Builder::ExtractServerData(RouteView& routeView)
{
  // server: allowed_methods, return, root, index, autoindex, client_max_body_size, error_page

  ExtractLocationData(routeView);
  (void)routeView;
}

void Builder::ExtractLocationData(RouteView& routeView)
{
  // location: allowed_methods, return, locationPrefix, root, alias, index, autoindex, client_max_body_size, error_page
  
  
  routes.emplace_back(routeView);
  (void)routeView;
}

void Builder::BuildRoutes()
{
  bool done = false;
  while (!done)
  {
    RouteView routeView;
    ExtractHttpData(routeView);
    done = true;
  }
  std::cout << "size routeViews: " << routes.size() << "\n";
}

void Builder::BuildCgiConfigs()
{
  
}
