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

#include <algorithm>
#include <cctype>
#include <string_view>

#include "string.hpp"

namespace
{
  bool IsToken(std::string_view sv)
  {
    using namespace std::string_view_literals;
    return sv.length() > 0 && std::all_of(sv.begin(), sv.end(),
                                          [](unsigned char uc)
                                          {
                                            return std::isalnum(uc) ||
                                                   "!#$%&'*+-.`^_{|}~"sv.find(uc) == std::string_view::npos;
                                          });
  }

  bool IsFieldValue(std::string_view value)
  {
    value = String::Trim(value);
    if (value.empty())
      return true;

    int double_quote_count{};
    for (char c : value)
    {
      if (!std::isprint(static_cast<unsigned char>(c)) && c != '\t')
        return false;
      if (c == '"')
        ++double_quote_count;
    }

    return (double_quote_count & 1) == 0;
  }
}  // namespace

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

  if (raw_response.IsEndofString() || !raw_response.NextLine())
    return false;

  HeaderField field;
  if (!SplitHeaderValue(raw_response.current_line, field))
    return false;

  field.type = DetectHeaderField(field.header);
  if (!field.IsValid())
    return false;

  // ONLY ONE OF EACH CGI FIELD ALLOWED
  // Optional fields

  return false;
}

CGIResponse::HeaderFieldType CGIResponse::DetectHeaderField(std::string_view header)
{
  using namespace std::string_view_literals;

  if (header == "Content-Type")
    return HeaderFieldType::ContentType;
  if (header == "Location")
    return HeaderFieldType::Location;
  if (header.length() == 3 && String::IsDigitOnly(header))
    return HeaderFieldType::Status;
  if (header.compare(0, "X-CGI-"sv.length(), "X-CGI-") == 0 && IsToken(header))
    return HeaderFieldType::Extension;
  if (IsToken(header))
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
