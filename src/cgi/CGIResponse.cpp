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

#include <optional>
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
    return ParseDocumentResponse(raw_response, cgi_field);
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
  if (!cgi::IsMediaType(content_type.value))
    return false;
  headers_.emplace(std::string{content_type.header}, std::string{content_type.value});

  if (!raw_response.NextLine())
    return false;

  HeaderField field;
  if (!SplitHeaderValue(raw_response.current_line, field))
    return false;

  field.type = DetectHeaderField(field.header);
  if (field.type == HeaderFieldType::Status)
  {
    std::optional<cgi::Status> status = cgi::ParseStatus(field.value);
    if (!status.has_value())
      return false;
    status_ = std::move(status.value());
  }
  else
  {
  }

  HeaderFieldType mask = HeaderFieldType::ContentType | HeaderFieldType::Status;
  while (raw_response.NextLine())
  {
    if (raw_response.current_line.empty())
      break;

    if (!SplitHeaderValue(raw_response.current_line, field))
      return false;  // Improper formatted

    HeaderFieldType current_type = DetectHeaderField(field.header);
    if (current_type == HeaderFieldType::Invalid || ((current_type & mask) != HeaderFieldType::Invalid))
      return false;  // Invalid or duplicate header found
    if (current_type == HeaderFieldType::Location)
      mask |= current_type;

    auto [it, inserted] = headers_.emplace(std::string{field.header}, std::string{field.value});
    if (!inserted)
      it->second.append(", ").append(field.value);
  }

  body_ = std::string{raw_response.SubstrRemaining()};
  return true;
}

/* ============================ FRIEND ===================================== */

CGIResponse::HeaderFieldType operator|(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
{
  return static_cast<CGIResponse::HeaderFieldType>(static_cast<int>(lhs) | static_cast<int>(rhs));
}

CGIResponse::HeaderFieldType operator&(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
{
  return static_cast<CGIResponse::HeaderFieldType>(static_cast<int>(lhs) & static_cast<int>(rhs));
}

CGIResponse::HeaderFieldType operator|=(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
{
  lhs = lhs | rhs;
  return lhs;
}

CGIResponse::HeaderFieldType operator&=(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
{
  lhs = lhs & rhs;
  return lhs;
}
