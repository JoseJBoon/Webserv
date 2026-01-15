/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPUtils.cpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 13:31:19 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/13 19:07:35 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPUtils.hpp"

#include <sys/stat.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <ctime>
#include <string_view>
#include <system_error>
#include <unordered_map>

#include "Logger.hpp"
#include "http/HTTPTypes.hpp"
#include "http/HTTPUtils.hpp"
#include "string.hpp"

namespace HTTP::wire
{
  //  A-Z, a-z, 0-9 and - _ . ~ do not need encoding
  // space, ?, &, =, %, /, # must be encoded
  // space -> %20, ? -> %3F, & -> %26, = -> %3D
  // eg input "hello world?test=1&value=2" -> output "hello%20world%3Ftest%3D1%26value%3D2"
  std::string URLEncode(std::string_view str)
  {
    std::string result;
    result.reserve(str.length() * 3);  // worst case every character becomes %HH

    for (unsigned char c : str)
    {
      if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
        result.push_back(static_cast<char>(c));
      else
        String::AppendHex(result, c);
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

  // if no . in the path, return default MIME type application/octet-stream
  std::string_view GetMimeType(const std::string_view path)
  {
    static const std::unordered_map<std::string, std::string> mimeTypes = {
        {"html", "text/html"},        {"htm", "text/html"},
        {"css", "text/css"},          {"js", "application/javascript"},
        {"json", "application/json"}, {"png", "image/png"},
        {"jpg", "image/jpeg"},        {"jpeg", "image/jpeg"},
        {"gif", "image/gif"},         {"ico", "image/x-icon"},
        {"svg", "image/svg+xml"},     {"pdf", "application/pdf"},
        {"txt", "text/plain"},        {"xml", "application/xml"}};

    constexpr std::string_view DEFAULT_MIME = "application/octet-stream";
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos)
      return DEFAULT_MIME;
    std::string ext(path.substr(dot + 1));
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c)
                   {
                     return static_cast<char>(std::tolower(c));
                   });
    auto it = mimeTypes.find(ext);
    if (it == mimeTypes.end())
      return DEFAULT_MIME;
    return it->second;
  }

//   std::string SerializeResponse(const HTTPResponse& response) {}
//   std::string MakeChunk(const std::string& data) {}
//   std::string MakeLastChunk(void) {}

}  // namespace HTTP::wire

namespace HTTP::validate
{
  bool HeaderName(std::string_view name)
  {
    if (name.empty())
      return false;
    for (unsigned char c : name)
    {
      if (HTTP_TCHAR.find(c) == std::string_view::npos)
        return false;
    }
    return true;
  }

  bool Path(std::string_view target)
  {
    if (target.empty() || target[0] != '/')
      return false;
    if (target.find('\0') != std::string_view::npos)
      return false;
    return true;
  }

  bool Target(std::string_view method, std::string_view target)
  {
    if (method == "OPTIONS" && target == "*")  // not sure we gonna handle it or not
      return true;
    if (!target.empty() && target[0] == '/')  // original form
      return Path(target);
    if (String::starts_with(target, "http://") || String::starts_with(target, "https://"))
      return false;
    return false;
  }

  bool HeaderValue(std::string_view value)
  {
    // Reject CR/LF and other CTLs (0x00-0x1F, 0x7F) except HTAB is sometimes tolerated.
    // We'll reject everything < 0x20 plus DEL, including HTAB for strictness,
    for (unsigned char c : value)
    {
      if (c == '\r' || c == '\n')
        return false;
      if (c < 0x20 || c == 0x7F)
        return false;
    }
    return true;
  }
}  // namespace HTTP::validate
