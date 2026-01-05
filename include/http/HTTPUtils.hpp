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

#include "HTTPTypes.hpp"

class HTTPResponse;

namespace HTTP
{
  namespace text
  {
    std::string_view Trim(std::string_view str);
    std::string ToLower(std::string_view str);
    void ToLowerInPlace(std::string& s);
    void AppendHex(std::string& result, unsigned char c);
  }  // namespace text

  namespace wire
  {
    std::string SerializeResponse(const HTTPResponse& res);

    // these are also “wire-format helpers”
    std::string URLEncode(std::string_view str);
    std::string URLDecode(std::string_view str);

    // “HTTP header value helpers”
    std::string_view GetMimeType(std::string_view path);
    std::string GetDate();

    // chunked transfer coding is wire framing
    std::string MakeChunk(std::string_view data);
    std::string MakeLastChunk();
  }  // namespace wire

  namespace validate
  {
    inline bool Version(std::string_view version)
    {
      return version == "HTTP/1.1";
    }

    inline bool Method(std::string_view method)
    {
      return HTTP::StringToMethod(method) != HTTP::Method::UNSUPPORTED;
    }

    inline bool SingleValueHeader(std::string_view header)
    {
      return header == "content-length" || header == "host" || header == "content-type" ||
             header == "content-encoding" || header == "connection";
    }

    bool Target(std::string_view method,std::string_view target);

    bool HeaderName(std::string_view name);

    bool Path(std::string_view target);

  }  // namespace validate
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
