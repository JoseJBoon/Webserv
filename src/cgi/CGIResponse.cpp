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

#include <string_view>

#include "cgi/CGIParsingRules.hpp"
#include "string.hpp"

/* ============================ PUBLIC  ===================================== */

CGIResponse::CGIResponse(std::string_view raw_response)
{
  RawResponse raw_data{raw_response, {}, 0};
  (void)ParseHeaders(raw_data);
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

bool CGIResponse::ParseHeaders(RawResponse& raw_response) noexcept
{
  using namespace std::string_view_literals;

  if (raw_response.IsEndOfString() || !raw_response.NextLine())
    return false;

  HeaderField cgi_field;
  if (!SplitHeaderValue(raw_response.current_line, cgi_field))
    return false;

  cgi_field.type = DetectHeaderField(cgi_field.header);
  if (!cgi_field.IsValid())
    return false;

  if (cgi_field.type == HeaderFieldType::ContentType)
    return ParseDocumentResponse(raw_response, cgi_field.value);
  else if (cgi_field.type == HeaderFieldType::Location)
    return false;  // Unsupported
  return false;
}

CGIResponse::HeaderFieldType CGIResponse::DetectHeaderField(std::string_view header) noexcept
{
  using namespace std::string_view_literals;

  if (header == "Content-Type")
    return HeaderFieldType::ContentType;
  if (header == "Location")
    return HeaderFieldType::Location;
  if (header.length() == 3 && String::IsDigitOnly(header))
    return HeaderFieldType::Status;
  if (header.compare(0, "X-CGI-"sv.length(), "X-CGI-") == 0 && cgi::IsToken(header))
    return HeaderFieldType::Extension;
  if (cgi::IsToken(header))
    return HeaderFieldType::Protocol;
  return HeaderFieldType::Invalid;
}

bool CGIResponse::SplitHeaderValue(std::string_view line, HeaderField& field) noexcept
{
  std::size_t delimiter{line.find_first_of(':')};
  if (delimiter == std::string_view::npos)
    return false;
  field.header = line.substr(0, delimiter);
  field.value = line.substr(delimiter + 1);
  return true;
}

bool CGIResponse::ParseDocumentResponse(RawResponse& raw_response, const HeaderField& content_type) noexcept
{
  if (!cgi::IsMediaType(content_type.value) || raw_response.IsEndOfString() || !raw_response.NextLine())
    return false;

  headers_.try_emplace(std::string{content_type.header}, std::string{content_type.value});

  HeaderField field;
  if (!SplitHeaderValue(raw_response.current_line, field))
    return false;

  field.type = DetectHeaderField(field.header);
  if (field.type == HeaderFieldType::Status)
  {
    auto status = cgi::ParseStatus(field.value);
  }

  return true;
}
