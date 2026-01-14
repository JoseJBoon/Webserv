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

#include <string>
#include <string_view>

#include "http/HTTPTypes.hpp"

class HTTPResponse;

namespace HTTP
{
  namespace wire
  {
    // these are also “wire-format helpers”
    std::string URLEncode(std::string_view str);
    std::string URLDecode(std::string_view str);
    std::string SerializeResponse(const HTTPResponse& response);
    std::string_view GetMimeType(const std::string_view path);
    std::string GetDate(void);
    std::string MakeChunk(const std::string& data);
    std::string MakeLastChunk(void);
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

    bool Target(std::string_view method, std::string_view target);

    bool HeaderName(std::string_view name);

    bool Path(std::string_view target);

    bool HeaderValue(std::string_view value);

  }  // namespace validate
}  // namespace HTTP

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
