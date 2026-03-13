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
    RawResponse data{raw_response, {}, 0};
    is_valid_ = Parse(data);
  }

  bool CGIResponse::IsValid(void) const noexcept
  {
    return is_valid_;
  }

  /* A Local redirect must be handled by the server as it was a regular HTTP request from the client */
  bool CGIResponse::IsLocalRedirect(void) const noexcept
  {
    auto it = headers_.find("Location");
    if (it == headers_.end())
    {
      return false;
    }
    return it->second[0] == '/';
  }

  const std::string& CGIResponse::LocalTarget(void) const noexcept
  {
    auto it = headers_.find("Location");
    if (it == headers_.end())
    {
      return kEmpty_;
    }
    return it->second;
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

    if (!body_.empty())
    {
      message.append("Content-Length: ").append(std::to_string(body_.length())).append("\r\n");
      message.append("\r\n");
      message.append(body_);
    }
    else
    {
      message.append("\r\n");
    }

    return message;
  }

  /* ============================ PRIVATE ===================================== */

  const std::string CGIResponse::kEmpty_{};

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
  bool CGIResponse::Parse(RawResponse& raw_response) noexcept
  {
    using namespace std::string_view_literals;

    const HeaderFieldType mask = ~(HeaderFieldType::Protocol | HeaderFieldType::Extension);
    bool has_empty_line = false;
    HeaderField field;
    HeaderFieldType has_field{HeaderFieldType::None};

    while (!raw_response.IsEndOfString() && raw_response.NextLine())
    {
      if (raw_response.current_line.empty())
      {
        body_ = raw_response.SubstrRemaining();
        has_empty_line = true;
        break;
      }

      field.ExtractHeaderField(raw_response.current_line);
      bool is_duplicate_cgi_field = ((has_field & mask) & field.type) != HeaderFieldType::None;
      if (field.type == HeaderFieldType::Invalid || is_duplicate_cgi_field ||
          (field.type == HeaderFieldType::ContentType && !cgi::IsMediaType(field.value)) ||
          (field.type == HeaderFieldType::Location && !cgi::IsLocation(field.value)) ||
          ((field.type == HeaderFieldType::Protocol || field.type == HeaderFieldType::Extension) &&
           !cgi::IsFieldContent(field.value)))
      {
        return false;
      }
      else if (field.type == HeaderFieldType::Status)
      {
        auto status = ParseStatus(field.value);
        if (!status.has_value())
        {
          return false;
        }
        status_ = status.value();
      }
      else
      {
        auto [it, inserted] = headers_.emplace(field.GetCanonicalizeHeader(), std::string{field.value});
        if (!inserted)
        {
          it->second.append(", ").append(field.value);
        }
      }
      has_field |= field.type;
    }

    if ((has_field & (HeaderFieldType::Location | HeaderFieldType::Status)) == HeaderFieldType::Location)
    {
      status_ = {302, "Found"};
    }

    return has_empty_line &&
           (has_field & (HeaderFieldType::ContentType | HeaderFieldType::Location)) != HeaderFieldType::None;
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

  /* ============================        ===================================== */

  void CGIResponse::HeaderField::ExtractHeaderField(std::string_view line)
  {
    using namespace std::string_view_literals;

    std::size_t delimiter{line.find_first_of(':')};
    if (delimiter == std::string_view::npos)
      return;

    header = line.substr(0, delimiter);
    value = String::Trim(line.substr(delimiter + 1));

    if (header == "Content-Type")
      type = HeaderFieldType::ContentType;
    else if (header == "Location")
      type = HeaderFieldType::Location;
    else if (header == "Status")
      type = HeaderFieldType::Status;
    else if (header.compare(0, "X-CGI-"sv.length(), "X-CGI-") == 0 && cgi::IsToken(header))
      type = HeaderFieldType::Extension;
    else if (cgi::IsToken(header))
      type = HeaderFieldType::Protocol;
    else
      type = HeaderFieldType::Invalid;
  }

  std::string CGIResponse::HeaderField::GetCanonicalizeHeader(void)
  {
    const HeaderFieldType mask{HeaderFieldType::ContentType | HeaderFieldType::Status | HeaderFieldType::Location |
                               HeaderFieldType::Extension};
    if ((type & mask) != HeaderFieldType::None)
    {
      return std::string(header);
    }
    return String::CanonicalizeHeader(header);
  }

  /* ============================ FRIEND ===================================== */

  std::ostream& operator<<(std::ostream& out, const CGIResponse& response)
  {
    return out << response.SerializeAsHttp();
  }

  CGIResponse::HeaderFieldType operator|(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
  {
    return static_cast<CGIResponse::HeaderFieldType>(static_cast<int>(lhs) | static_cast<int>(rhs));
  }

  CGIResponse::HeaderFieldType operator&(CGIResponse::HeaderFieldType lhs, CGIResponse::HeaderFieldType rhs)
  {
    return static_cast<CGIResponse::HeaderFieldType>(static_cast<int>(lhs) & static_cast<int>(rhs));
  }

  CGIResponse::HeaderFieldType operator~(CGIResponse::HeaderFieldType type)
  {
    return static_cast<CGIResponse::HeaderFieldType>(~static_cast<int>(type));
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
