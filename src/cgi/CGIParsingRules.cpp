#include "cgi/CGIParsingRules.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string_view>

#include "string.hpp"

namespace cgi
{
  bool IsToken(std::string_view token)
  {
    using namespace std::string_view_literals;
    return !token.empty() && std::all_of(token.begin(), token.end(),
                                         [](unsigned char uc)
                                         {
                                           return std::isalnum(uc) ||
                                                  "!#$%&'*+-.`^_{|}~"sv.find(uc) != std::string_view::npos;
                                         });
  }

  bool IsQuotedString(std::string_view quoted_string)
  {
    return quoted_string.length() > 1 && (*quoted_string.begin() == '"' && *(quoted_string.end() - 1) == '"') &&
           std::all_of(quoted_string.begin() + 1, quoted_string.end() - 2,
                       [](unsigned char uc)
                       {
                         return uc != '"' && (uc == '\t' || std::isprint(uc));
                       });
  }

  bool IsText(std::string_view text)
  {
    return text.length() > 0 && std::all_of(text.begin(), text.end(),
                                            [](unsigned char uc)
                                            {
                                              return std::isprint(uc);
                                            });
  }

  bool IsParameter(std::string_view parameter)
  {
    std::size_t equal_sign = parameter.find_first_of('=');
    if (equal_sign == parameter.npos)
      return false;

    std::string_view attribute{parameter.substr(0, equal_sign)};
    std::string_view value{parameter.substr(equal_sign + 1)};
    return IsToken(attribute) && (IsToken(value) || IsQuotedString(value));
  }

  bool IsMediaType(std::string_view media_type)
  {
    if (media_type.empty())
      return true;

    std::size_t slash = media_type.find_first_of('/');
    if (slash == std::string_view::npos)
      return false;

    std::size_t semicolon = media_type.find_first_of(';', slash);
    if (semicolon == std::string_view::npos)
      semicolon = media_type.length();

    std::string_view type{media_type.substr(0, slash)};
    std::string_view subtype{media_type.substr(slash + 1, semicolon - slash - 1)};
    if (!IsToken(type) || !IsToken(subtype))
      return false;

    while (semicolon != media_type.length())
    {
      std::size_t end_of_parameter = media_type.find_first_of(';', semicolon + 1);
      if (end_of_parameter == media_type.npos)
        end_of_parameter = media_type.length();

      if (!IsParameter(media_type.substr(semicolon + 1, end_of_parameter - semicolon - 1)))
        return false;

      semicolon = end_of_parameter;
    }

    return true;
  }

  /*
   * Status Rule:
   * Status         = "Status:" status-code SP reason-phrase NL
   * status-code    = "200" | "302" | "400" | "501" | extension-code
   * extension-code = 3digit
   * reason-phrase  = *TEXT
   */
  std::optional<Status> ParseStatus(std::string_view status)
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
    if (!IsText(reason))
      return std::nullopt;
    return Status{static_cast<int>(status_code), std::string(reason)};
  }
}  // namespace cgi
