/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPUtils.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/09 13:31:19 by bewong            #+#    #+#             */
/*   Updated: 2026/01/05 14:03:40 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPUtils.hpp"

#include <sys/stat.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <string_view>
#include <system_error>
#include <unordered_map>

#include "Logger.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPTypes.hpp"
#include "http/HTTPUtils.hpp"
#include "webserv.hpp"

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

  void ToLowerInPlace(std::string& str)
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
  std::string URLEncode(std::string_view str)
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
    if (dot == std::string_view::npos)
      return DEFAULT_MIME;

    std::string ext(path.substr(dot + 1));
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c)
                   {
                     return std::tolower(c);
                   });

    auto it = mimeTypes.find(ext);
    return (it != mimeTypes.end()) ? it->second : DEFAULT_MIME;
  }

  // RFC 7231 Section 7.1.1.1 Date, Last-Modified, Expires eg Sun, 06 Nov 1994 08:49:37 GMT
  std::string GetDate(void)
  {
    using sclock = std::chrono::system_clock;
    auto now = sclock::now();
    std::time_t t = sclock::to_time_t(now);

    std::tm tm{};
    gmtime_r(&t, &tm);

    char buf[64];
    if (strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", &tm) > 0)
      return std::string(buf);
    Logger::Log(LogLevel::ERROR, "strftime exceeded buffer size");
    return "";
  }

  // MakeChunk("Hello") → "5\r\nHello\r\n"
  std::string MakeChunk(const std::string& data)
  {
    std::string result;
    // Reserve space for hex size + \r\n + data + \r\n
    result.reserve(16 + data.size() + 4);
    static const char hexDigits[] = "0123456789abcdef";
    char hex[16];
    char* p = hex + sizeof(hex);
    size_t size = data.size();
    do
    {
      *--p = hexDigits[size & 0x0F];
      size >>= 4;
    } while (size > 0);

    result.append(p, hex + sizeof(hex) - p);  // Add hex digits
    result += HTTP::CRLF;                      // Add CRLF
    result += data;                           // Add data
    result += HTTP::CRLF;                      // Add final CRLF

    return result;
  }

  // MakeLastChunk creates the final chunk in a chunked transfer.
  // Returns "0\r\n\r\n":
  // - "0" for zero-length chunk (no more data)
  // - "\r\n" end of chunk size
  // - "\r\n" end of final chunk (empty trailer)
  std::string MakeLastChunk(void)
  {
    return "0\r\n\r\n";
  }

//   std::string SerializeResponse(const HTTPResponse& res)
//   {
//     std::string out;

//     // status line
//     out += res.GetVersion();
//     out += ' ';
//     out += std::to_string(res.GetStatusCode());
//     out += ' ';
//     out += res.GetReason();
//     out += HTTP::CRLF;

//     // header
//     const auto& headers = res.GetHeaders();
//     for (const auto& [key, value] : headers)
//     {
//       out += key;
//       out += ' ';
//       out += value;
//       out += HTTP::CRLF;
//     }

//     // end of headers
//     out += HTTP::CRLF;

//     // body
//     out += res.GetBody();

//     return out;
//   }
}  // namespace HTTP::wire

namespace HTTP::validate
{
  bool HeaderName(std::string_view name)
  {
    if (name.empty())
      return false;
    for (unsigned char c : name)
    {
      if (!(std::isalnum(c) ||
          c == '!' || c == '#' || c == '$' || c == '%' ||
          c == '&' || c == '\'' || c == '*'|| c == '+' ||
          c == '-' || c == '.' || c == '^' || c == '_' ||
          c == '`' || c == '|' || c == '~'))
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
    if (method == "OPTIONS" && target == "*") // not sure we gonna handle it or not
      return true;

    if (!target.empty() && target[0] == '/') // original form
      return Path(target);

    if (starts_with(target, "http://") || starts_with(target, "https://"))
      return false;

    return false;
  }
}  // namespace HTTP::validate
