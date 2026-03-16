/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIParsingRules.hpp                                :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/29 14:09:49 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/29 14:09:50 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGIPARSINGRULES_H_
#define CGIPARSINGRULES_H_

#include <optional>
#include <string_view>

#include "cgi/CGIResponse.hpp"

namespace cgi
{
  class CGIParser
  {
    public:
      CGIParser(void) = delete;
      CGIParser(const CGIParser& other) = delete;
      CGIParser(CGIParser&& other) noexcept = delete;
      ~CGIParser(void) = delete;

      static bool IsToken(std::string_view token);
      static bool IsQuotedString(std::string_view quoted_string);
      static bool IsText(std::string_view text);
      static bool IsParameter(std::string_view parameter);
      static bool IsMediaType(std::string_view media_type);
      static bool IsFieldContent(std::string_view field);
      static bool IsLocation(std::string_view location);

      static std::optional<CGIResponse::Status> ParseStatus(std::string_view status);
      static std::optional<CGIResponse> Parse(std::string_view raw_response);

    private:
      struct Parser
      {
          bool NextLine(void);
          bool IsEndOfString(void);
          std::string_view SubstrRemaining(void);

          std::string_view data;
          std::size_t last_pos{0};
      };

      struct HeaderField
      {
          void ExtractHeaderField(std::string_view line);
          std::string GetCanonicalizeHeader(void);

          std::string_view header;
          std::string_view value;
      };
  };

}  // namespace cgi
#endif
