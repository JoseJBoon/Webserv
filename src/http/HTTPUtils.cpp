/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPUtils.cpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.ccodam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 13:31:19 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/02 11:17:28 by bewong        ########   codam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPUtils.hpp"

#include <sys/stat.h>

#include <cctype>
#include <charconv>
#include <ctime>
#include <string_view>
#include <system_error>

#include "http/HTTPTypes.hpp"
#include "http/HTTPUtils.hpp"

namespace HTTP::text
{
  std::string_view Trim(std::string_view str)
  {
    size_t start = str.find_first_not_of(HTTP::WHITESPACE);
    if (start == std::string::npos)
      return {};
    size_t end = str.find_last_not_of(HTTP::WHITESPACE);
    return str.substr(start, end - start + 1);
  }

  std::string ToLower(std::string_view str)
  {
    std::string out;
    out.reserve(str.size());

    for (char c : str)
    {
      unsigned char uc = static_cast<unsigned char>(c);
      out.push_back(static_cast<char>(std::tolower(uc)));
    }
    return out;
  }

  void ToLowerInPlace(std::string& str)  // didnt use
  {
    for (char& c : str)
    {
      unsigned char uc = static_cast<unsigned char>(c);
      c = static_cast<char>(std::tolower(uc));
    }
  }

  void AppendHex(std::string& result, unsigned char c)
  {
    static const char hex[] = "0123456789ABCDEF";

    result += '%';
    result += hex[c >> 4];
    result += hex[c & 0x0F];
  }
}  // namespace HTTP::text

namespace HTTP::wire
{
  //  A-Z, a-z, 0-9 and - _ . ~ do not need encoding
  // space, ?, &, =, %, /, # must be encoded
  // space -> %20, ? -> %3F, & -> %26, = -> %3D
  // eg input "hello world?test=1&value=2" -> output "hello%20world%3Ftest%3D1%26value%3D2"
  std::string URLEncode(std::string_view str)  // didnt use
  {
    std::string result;
    result.reserve(str.length() * 3);  // worst case every character becomes %HH

    for (unsigned char c : str)
    {
      if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
        result.push_back(static_cast<char>(c));
      else
        HTTP::text::AppendHex(result, c);
    }
    return result;
  }

  std::string URLDecode(std::string_view str)
  {
    std::string result;
    result.reserve(str.size());

    for (std::size_t i = 0; i < str.size(); ++i)
    {
      if (str[i] == '%' && i + 2 < str.size())
      {
        unsigned int byte = 0;
        const char* start = str.data() + i + 1;  // 1st hex digit
        const char* end = str.data() + i + 3;    // one past 2nd hex digit

        auto [ptr, ec] = std::from_chars(start, end, byte, 16);
        if (ec == std::errc() && ptr == end && byte <= 0xFF)
        {
          result.push_back(static_cast<char>(byte));
          i += 2;
          continue;
        }
      }
      if (str[i] == '+')  // HTML form style: '+' means space
        result.push_back(' ');
      else
        result.push_back(str[i]);
    }
    return result;
  }
}  // namespace HTTP::wire
