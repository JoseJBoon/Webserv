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
#include <ostream>
#include <string>
#include <string_view>

#include "cgi/CGIParsingRules.hpp"
#include "string.hpp"

namespace cgi
{
  /* ============================ PUBLIC  ===================================== */

  CGIResponse::CGIResponse(std::string_view raw_response) noexcept
  {
    RawResponse raw_data{raw_response, {}, 0};
    type_ = ParseResponse(raw_data);
  }

  bool CGIResponse::IsValid(void) const noexcept
  {
    return type_ != CGIResponseType::kInvalidResponse;
  }

  CGIResponse::CGIResponseType CGIResponse::GetType(void) const noexcept
  {
    return type_;
  }

  std::string CGIResponse::SerializeAsHttp(void) const
  {
    std::string message;
    message.reserve(1024 + body_.size());

    message.append("HTTP/1.1 ");
    message.append(std::to_string(status_.status_code)).append(" ").append(status_.reason);
    message.append("\r\n");

    if (headers_.count("Server") == 0)
      message.append("Server: ").append("webserve/0.1").append("\r\n");
    if (headers_.count("Date") == 0)
    {
      char buffer[256];
      message.append("Date: ").append(String::GMTCstring(buffer, sizeof(buffer))).append("\r\n");
    }

    for (const auto& [key, value] : headers_)
      message.append(key).append(": ").append(value).append("\r\n");
    message.append("Content-Length: ").append(std::to_string(body_.length())).append("\r\n");

    message.append("\r\n");
    message.append(body_);  // TODO: support chunk mode?

    return message;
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

  CGIResponse::CGIResponseType CGIResponse::ParseResponse(RawResponse& raw_response) noexcept
  {
    using namespace std::string_view_literals;

    if (raw_response.IsEndOfString() || !raw_response.NextLine())
      return CGIResponseType::kInvalidResponse;

    HeaderField cgi_field;
    if (!SplitHeaderValue(raw_response.current_line, cgi_field))
      return CGIResponseType::kInvalidResponse;

    cgi_field.type = DetectHeaderField(cgi_field.header);
    if (!cgi_field.IsValid())
      return CGIResponseType::kInvalidResponse;

    if (cgi_field.type == HeaderFieldType::ContentType)
      return ParseDocumentResponse(raw_response, cgi_field);
    // else if (cgi_field.type == HeaderFieldType::Location)
    //   return CGIResponseType::kInvalidResponse;  // TODO: Add support for Location response types
    return CGIResponseType::kInvalidResponse;
  }

  /*
   * Status Rule:
   * Status         = "Status:" status-code SP reason-phrase NL
   * status-code    = "200" | "302" | "400" | "501" | extension-code
   * extension-code = 3digit
   * reason-phrase  = *TEXT
   */

  std::optional<CGIResponse::Status> CGIResponse::ParseStatus(std::string_view status) const noexcept
  {
    if (status.length() < 3)
      return std::nullopt;
    std::size_t status_code;
    if (!String::ConvertToNumber(status.substr(0, 3), status_code))
      return std::nullopt;

    if (status.length() == 3)
      return Status{static_cast<int>(status_code), ""};

    if (status.length() == 4 || status[3] != ' ' || std::isspace(status[4]))
      return std::nullopt;

    std::string_view reason{status.substr(4)};
    if (!cgi::IsText(reason))
      return std::nullopt;
    return Status{static_cast<int>(status_code), std::string(reason)};
  }

  CGIResponse::HeaderFieldType CGIResponse::DetectHeaderField(std::string_view header) const noexcept
  {
    using namespace std::string_view_literals;

    if (header == "Content-Type")
      return HeaderFieldType::ContentType;
    if (header == "Location")
      return HeaderFieldType::Location;
    if (header == "Status")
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
    field.value = String::Trim(line.substr(delimiter + 1));
    return true;
  }

  CGIResponse::CGIResponseType CGIResponse::ParseDocumentResponse(RawResponse& raw_response,
                                                                  const HeaderField& content_type) noexcept
  {
    if (!cgi::IsMediaType(content_type.value))
      return CGIResponseType::kInvalidResponse;
    headers_.emplace(std::string{content_type.header}, std::string{content_type.value});

    HeaderField field;
    HeaderFieldType mask = HeaderFieldType::ContentType;
    bool has_empty_new_line = false;
    while (raw_response.NextLine())
    {
      if (raw_response.current_line.empty())
      {
        has_empty_new_line = true;
        break;
      }

      if (!SplitHeaderValue(raw_response.current_line, field))
        return CGIResponseType::kInvalidResponse;

      HeaderFieldType current_type = DetectHeaderField(field.header);
      if (current_type == HeaderFieldType::Invalid || ((current_type & mask) != HeaderFieldType::Invalid))
      {
        return CGIResponseType::kInvalidResponse;
      }
      else if (current_type == HeaderFieldType::Status)
      {
        std::optional<Status> status = ParseStatus(field.value);
        if (!status.has_value())
          return CGIResponseType::kInvalidResponse;
        status_ = std::move(status.value());
      }
      else if (current_type == HeaderFieldType::Location)
      {
        // TODO: Location parsing needed
        headers_.emplace(std::string{field.header}, std::string{field.value});
        mask |= current_type;
      }
      else
      {
        auto [it, inserted] = headers_.emplace(String::CanonicalizeHeader(field.header), std::string{field.value});
        if (!inserted)
          it->second.append(", ").append(field.value);
      }
      mask |= HeaderFieldType::Status;
    }

    body_ = std::string{raw_response.SubstrRemaining()};
    if (!has_empty_new_line)
      return CGIResponseType::kInvalidResponse;
    return CGIResponseType::kDocumentResponse;
  }

  /* ============================ FRIEND ===================================== */

  std::ostream& operator<<(std::ostream& out, const CGIResponse& response)
  {
    std::string buffer;

    if (response.type_ == CGIResponse::CGIResponseType::kDocumentResponse)
      buffer.append("CGI Document Reponse");
    else if (response.type_ == CGIResponse::CGIResponseType::kLocalRedirectResponse)
      buffer.append("CGI Local Redirect Response");
    else if (response.type_ == CGIResponse::CGIResponseType::kClientRedirectResponse)
      buffer.append("CGI Client Redirect Response");
    else if (response.type_ == CGIResponse::CGIResponseType::kClientRedirectDocumentResponse)
      buffer.append("CGI Client Redirect Document Response");
    else
      buffer.append("CGI Invalid Response");

    buffer.append(" ").append(std::to_string(response.status_.status_code));
    buffer.append(" ").append(response.status_.reason).append("\n");

    for (const auto& [key, value] : response.headers_)
      buffer.append(key).append(":").append(value).append("\n");

    buffer.append(response.body_);

    return out << buffer;
  }

  CGIResponse::HeaderFieldType operator|(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
  {
    return static_cast<CGIResponse::HeaderFieldType>(static_cast<int>(lhs) | static_cast<int>(rhs));
  }

  CGIResponse::HeaderFieldType operator&(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
  {
    return static_cast<CGIResponse::HeaderFieldType>(static_cast<int>(lhs) & static_cast<int>(rhs));
  }

  CGIResponse::HeaderFieldType& operator|=(CGIResponse::HeaderFieldType& lhs, CGIResponse::HeaderFieldType rhs)
  {
    lhs = lhs | rhs;
    return lhs;
  }

  CGIResponse::HeaderFieldType& operator&=(CGIResponse::HeaderFieldType& lhs, CGIResponse::HeaderFieldType rhs)
  {
    lhs = lhs & rhs;
    return lhs;
  }
}  // namespace cgi
