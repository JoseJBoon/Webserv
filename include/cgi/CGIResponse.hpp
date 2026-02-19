/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIResponse.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/20 15:28:24 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/20 15:28:31 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGIRESPONSE_H_
#define CGIRESPONSE_H_

#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <unordered_map>

namespace cgi
{
  class CGIResponse
  {
    public:
      CGIResponse(void) = default;
      CGIResponse(std::string_view raw_response) noexcept;
      CGIResponse(const CGIResponse&) = default;
      CGIResponse(CGIResponse&&) = default;

      CGIResponse& operator=(const CGIResponse&) = default;
      CGIResponse& operator=(CGIResponse&&) = default;

      enum class CGIResponseType
      {
        kDocumentResponse,                // Content-Type [status] *other-field NL [response-body]
        kLocalRedirectResponse,           // local-Location NL
        kClientRedirectResponse,          // client-Location *extension-field NL
        kClientRedirectDocumentResponse,  // client-Location Status Content-Type *other-field NL response-body
        kInvalidResponse
      };

      bool IsValid(void) const noexcept;
      CGIResponseType GetType(void) const noexcept;

      friend std::ostream& operator<<(std::ostream& out, const CGIResponse& response);
      // friend std::ostream& operator<<(std::ostream& out, const Socket& socket);

    private:
      enum class HeaderFieldType
      {
        Invalid = 0x00,      // None
        Protocol = 0x01,     // any generic field that fits token will be considered a protocol field
        Extension = 0x02,    // X-CGI- prefix
        ContentType = 0x04,  // Content-Type:
        Location = 0x08,     // Location:
        Status = 0x10,       // Status: status-code SP reason-phrase NL
        CGIField = ContentType | Location | Status
      };

      struct HeaderField
      {
          std::string_view header;
          std::string_view value;
          HeaderFieldType type = HeaderFieldType::Invalid;

          bool IsValid(void)
          {
            return type != HeaderFieldType::Invalid;
          }
      };

      struct Status
      {
          int status_code;
          std::string reason;
      };

      struct RawResponse
      {
          std::string_view data;
          std::string_view current_line;
          std::size_t last_pos;

          // TODO: consider supporting line folding with \r\n\s
          bool NextLine(void)
          {
            std::size_t nl_pos = data.find_first_of('\n', last_pos);
            if (nl_pos == std::string_view::npos)
              return false;
            current_line = data.substr(last_pos, nl_pos - last_pos);
            last_pos = nl_pos + 1;
            return true;
          }

          std::string_view SubstrRemaining(void)
          {
            return data.substr(last_pos);
          }

          bool IsEndOfString(void)
          {
            return last_pos >= data.length();
          }
      };

      using CGIHeaders = std::unordered_map<std::string, std::string>;

      CGIResponseType ParseResponse(RawResponse& raw_response) noexcept;
      std::optional<Status> ParseStatus(std::string_view status) const noexcept;
      HeaderFieldType DetectHeaderField(std::string_view header) const noexcept;
      bool SplitHeaderValue(std::string_view line, HeaderField& field) noexcept;

      CGIResponseType ParseDocumentResponse(RawResponse& raw_response, const HeaderField& content_type) noexcept;

      friend HeaderFieldType operator|(HeaderFieldType lhs, HeaderFieldType rhs);
      friend HeaderFieldType operator&(HeaderFieldType lhs, HeaderFieldType rhs);
      friend HeaderFieldType& operator|=(HeaderFieldType& lhs, HeaderFieldType rhs);
      friend HeaderFieldType& operator&=(HeaderFieldType& lhs, HeaderFieldType rhs);

      CGIResponseType type_;  // Must be determined by the header
      CGIHeaders headers_;    // Should be one or more and NL separates it from the body
      // TODO: use string_view and point to the part where body starts within the raw_response. (transfer ownership)
      std::string body_;  // Depends on the type; Can be Null/Empty and body is complete on recv of EOF
      Status status_{200, "OK"};

#ifdef UNIT_TEST
    public:
      const Status& GetStatus(void) const noexcept
      {
        return status_;
      }
      const std::string& GetBody(void) const noexcept
      {
        return body_;
      }
      const CGIHeaders& GetHeaders(void) const noexcept
      {
        return headers_;
      }
#endif
  };
}  // namespace cgi
#endif  // CGIRESPONSE_H_
