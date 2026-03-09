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

void Builder::GetIndex(Node& node, RouteView& routeView)
{
  for (Node& dir : node.directives)
  {
    if (dir.name == Identifier::Index)
    {
      routeView.index = dir.params[0].lexeme;
      // std::cout << routeView.index << std::endl;
    }
  }
}

void Builder::GetAutoindex(Node& node, RouteView& routeView)
{
  for (Node& dir : node.directives)
  {
    if (dir.name == Identifier::Autoindex)
    {
      if (dir.params[0].lexeme == "on")
      {
        routeView.autoindex = true;
      }
      // std::cout << routeView.autoindex << std::endl;
    }
  }
}

void Builder::GetClientMaxBody(Node& node, RouteView& routeView)
{
  for (Node& dir : node.directives)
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
    }
  }
}

void Builder::ExtractHttpData(RouteView& routeView)
{
  // http: index, autoindex, client_max_body_size, 

  Node& http = GetHttpNode();

  GetIndex(http, routeView);
  GetAutoindex(http, routeView);
  GetClientMaxBody(http, routeView);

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
