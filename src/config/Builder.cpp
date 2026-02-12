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

Builder::Builder(Lexer& lexer, Parser& parser)
  : lexer_(lexer)
  , parser_(parser)
  , error_(false)
{

}

//////////////////// PUBLIC ////////////////////

void Builder::Build()
{

}

bool Builder::GetError() const
{
  return error_;
}

std::filesystem::path Builder::GetDocumentRoot(std::filesystem::path location)
{
  return documentRoots_.at(location);
}

CgiConfigs& Builder::GetCgiConfigs()
{

}

RouteView& Builder::GetRouteView()
{

}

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