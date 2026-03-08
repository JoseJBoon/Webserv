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
  , ast_(parser_.GetAst())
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

void Builder::ExtractHttpData(RouteView& routeView)
{
  // http: index, autoindex, client_max_body_size, error_page

  (void)routeView;
}

void Builder::ExtractServerData(RouteView& routeView)
{
  // server: allowed_methods, return, root, index, autoindex, client_max_body_size, error_page
  (void)routeView;
}

void Builder::ExtractLocationData(RouteView& routeView)
{
  // location: allowed_methods, return, locationPrefix, root, alias, index, autoindex, client_max_body_size, error_page
  (void)routeView;
}

void Builder::BuildRoutes()
{
  bool done = false;
  while (!done)
  {
    RouteView routeView;
    ExtractHttpData(routeView);
    ExtractServerData(routeView);
    ExtractLocationData(routeView);
    routes.emplace_back(routeView);
    done = true;
  }
  std::cout << "size routeViews: " << routes.size() << "\n";
}

void Builder::BuildCgiConfigs()
{
  
}