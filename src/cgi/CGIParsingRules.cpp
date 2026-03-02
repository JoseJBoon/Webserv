#include "cgi/CGIParsingRules.hpp"

#include <algorithm>
#include <cctype>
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
           std::all_of(quoted_string.begin() + 1, quoted_string.end() - 1,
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
    parameter = String::Trim(parameter);
    std::size_t equal_sign = parameter.find_first_of('=');
    if (equal_sign == parameter.npos)
      return false;

    std::string_view attribute{parameter.substr(0, equal_sign)};
    std::string_view value{parameter.substr(equal_sign + 1)};
    return IsToken(attribute) && (IsQuotedString(value) || IsToken(value));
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
    std::string_view subtype{String::RightTrim(media_type, semicolon, slash + 1)};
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
}  // namespace cgi
