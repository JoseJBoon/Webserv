/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIResponse.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/20 15:28:16 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/20 15:28:53 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CGIResponse.hpp"

#include <string>
#include <string_view>

/* ============================ PUBLIC  ===================================== */

CGIResponse::CGIResponse(std::string_view raw_response)
{
  (void)ParseHeaders(raw_response);
}

/* ============================ PRIVATE ===================================== */

/*
 header-field    = CGI-field | other-field
 CGI-field       = Content-Type | Location | Status
 other-field     = protocol-field | extension-field
 protocol-field  = generic-field
 extension-field = generic-field
 generic-field   = field-name ":" [ field-value ] NL
 field-name      = token
 field-value     = *( field-content | LWSP )
 field-content   = *( token | separator | quoted-string )
 */

bool CGIResponse::ParseHeaders(std::string_view raw_response) noexcept
{
  using namespace std::string_view_literals;

  // starts with Content-Type: | Location:
  // Header line
  std::size_t nl = raw_response.find_first_of('\n');
  if (nl == std::string_view::npos)
    return false;
  std::string_view line = raw_response.substr(nl);
  if (line.empty())
    return false;

  std::string_view header;
  std::string_view value;

  if (line.compare(0, "Content-Type"sv.length(), "Content-Type") == 0)
  {
    // value of content type can be trimmed... follows the rule of media-type
    // followed by !optional! status
    // followed by n more fields..
    // followed by NL
  }
  else if (line.compare(0, "Location:"sv.length(), "Location:") == 0)
  {
  }
  else
  {
    return false;
  }

  // Optional fields

  return false;
}

bool CGIResponse::SplitHeader(std::string_view line, std::string_view& header, std::string_view& value) noexcept
{
  std::size_t delimiter{line.find_first_of(':')};
  if (delimiter == std::string_view::npos)
    return false;
  header = line.substr(0, delimiter);
  value = line.substr(delimiter + 1);
  return true;
}
