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

void Builder::BuildRouteViews()
{

}

void Builder::BuildCgiConfigs()
{
  
}