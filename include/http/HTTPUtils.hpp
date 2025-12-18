/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPUtils.hpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:29:39 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/02 15:29:39 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPUTILS_HPP
#define HTTPUTILS_HPP

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>

class HTTPResponse;

namespace http
{
  namespace text
  {
    std::string_view Trim(std::string_view str);
    std::string ToLower(std::string_view str);
    void ToLowerInPlace(std::string& s);
  }  // namespace text

  namespace header
  {  // header semantics & helpers (case-insensitive lookups, parsing values)
  }

  namespace body
  {  // body framing decisions (content-length vs chunked, etc.)
  }

  namespace url
  {
    std::string URLEncode(std::string_view str);
    std::string URLDecode(std::string_view str);

  }  // namespace url

  namespace date
  {
    std::string GetDate(void);
  }

  namespace mime
  {
    std::string_view GetMimeType(std::string_view path);
  }

  namespace wire
  {  // serialize/deserialize to/from the wire format
    namespace serialize
    {
      std::string SerializeResponse(const HTTPResponse& res);
    }
    namespace chunked
    {
      std::string MakeChunk(std::string_view data);
      std::string MakeLastChunk(void);
    }  // namespace chunked

    namespace validate
    {
      constexpr bool IsValidVersion(std::string_view version)
      {
        return version == "HTTP/1.1";
      }

      constexpr bool IsValidMethod(std::string_view method)
      {
        return method == "GET" || method == "POST" || method == "PUT" || method == "DELETE" || method == "HEAD" ||
               method == "OPTIONS";
      }

      constexpr bool IsSingleValueHeader(std::string_view header)
      {
        return header == "content-length" || header == "host" || header == "content-type" ||
               header == "content-encoding" || header == "connection";
      }

      inline bool IsValidHeaderName(std::string_view name)
      {
        if (name.empty())
          return false;

        auto is_alpha = [](unsigned char c)
        {
          return std::isalpha(c) != 0;
        };
        auto is_alnum = [](unsigned char c)
        {
          return std::isalnum(c) != 0;
        };

        if (!is_alpha(static_cast<unsigned char>(name[0])) && name[0] != '*')
          return false;

        for (unsigned char c : name)
        {
          if (!is_alnum(c) && c != '-' && c != '_' && c != '.')
            return false;
        }
        return true;
      }
    }  // namespace validate
  }  // namespace wire

  namespace HTTPValidation
  {

  }  // namespace HTTPValidation

}  // namespace http

/*HTTPResponse {
    status = 200
    reason = "OK"
    headers = { "content-length": "5" }
    body = "Hello"
  }
-->HTTP/1.1 200 OK\r\n
Content-Length: 5\r\n
\r\n
Hello

*/

#endif  // HTTPUTILS_HPP
