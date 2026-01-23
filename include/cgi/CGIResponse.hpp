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

    using CGIHeaders = std::unordered_map<std::string, std::string>;

    bool ParseHeaders(std::string_view raw_response) noexcept;
    bool SplitHeader(std::string_view line, std::string_view& header, std::string_view value) noexcept;

    bool ValidateBody(void) noexcept;

    CGIResponseType type_;  // Must be determined by the header
    CGIHeaders headers_;    // Should be one or more and NL separates it from the body
    // TODO: use string_view and point to the part where body starts within the raw_response. (transfer ownership)
    std::string body_;      // Depends on the type; Can be Null/Empty and body is complete on recv of EOF
    int16_t status_ = 200;  // Depends on the type
};

#endif  // CGIRESPONSE_H_
