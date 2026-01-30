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

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

class CGIResponse
{
  public:
    CGIResponse(void) = default;
    CGIResponse(std::string_view raw_response);
    CGIResponse(const CGIResponse&) = default;
    CGIResponse(CGIResponse&&) = default;

    CGIResponse& operator=(const CGIResponse&) = default;
    CGIResponse& operator=(CGIResponse&&) = default;

    bool IsValid(void) const noexcept;

  private:
    enum class CGIResponseType
    {
      kDocumentResponse,                // Content-Type [status] *other-field NL [response-body]
      kLocalRedirectResponse,           // local-Location NL
      kClientRedirectResponse,          // client-Location *extension-field NL
      kClientRedirectDocumentResponse,  // client-Location Status Content-Type *other-field NL response-body
      kInvalidResponse
    };

    enum class HeaderFieldType
    {
      Invalid,      // None
      Protocol,     // any generic field that fits token will be considered a protocol field
      Extension,    // X-CGI- prefix
      ContentType,  // Content-Type:
      Location,     // Location:
      Status        // Status: status-code SP reason-phrase NL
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

    struct RawResponse
    {
        std::string_view data;
        std::string_view current_line;
        std::size_t last_pos;

        // TODO: consider supporting line folding with \r\n\s
        bool NextLine(void)
        {
          std::size_t nl_pos = data.find_first_of(last_pos, '\n');
          if (nl_pos == std::string_view::npos)
            return false;
          current_line = data.substr(last_pos, nl_pos - last_pos);
          last_pos = nl_pos + 1;
          return true;
        }

        bool IsEndOfString(void)
        {
          return last_pos >= data.length();
        }
    };

    using CGIHeaders = std::unordered_map<std::string, std::string>;

    bool ParseHeaders(RawResponse& raw_response) noexcept;
    HeaderFieldType DetectHeaderField(std::string_view header) noexcept;
    bool SplitHeaderValue(std::string_view line, HeaderField& field) noexcept;

    bool ParseDocumentResponse(RawResponse& raw_response, const HeaderField& content_type) noexcept;

    // TODO: unneeded :question_mark:?
    bool ValidateBody(void) noexcept;

    CGIResponseType type_;  // Must be determined by the header
    CGIHeaders headers_;    // Should be one or more and NL separates it from the body
    // TODO: use string_view and point to the part where body starts within the raw_response. (transfer ownership)
    std::string body_;  // Depends on the type; Can be Null/Empty and body is complete on recv of EOF
    // int16_t status_ = 200;  // Depends on the type
    Status status_{200, "OK"};
};

#endif  // CGIRESPONSE_H_
