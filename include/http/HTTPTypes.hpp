/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPTypes.hpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/11 14:54:12 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/17 18:22:10 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPTYPES_HPP
#define HTTPTYPES_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

using HTTPHeaders = std::unordered_map<std::string, std::string>;

inline constexpr std::string_view HTTP_CRLF = "\r\n";
inline constexpr std::string_view HTTP_WHITESPACE = " \t\v\r\n";
inline constexpr const char HTTP_VERSION[] = "HTTP/1.1";
inline constexpr std::string_view SERVER_NAME = "Webserv/1.0";

enum class HTTPMethod : std::uint8_t
{
  GET,
  POST,
  PUT,
  DELETE_,
  UNSUPPORTED
};

inline constexpr std::string_view METHOD_STR[] = {"GET", "POST", "PUT", "DELETE", "UNSUPPORTED"};

struct MethodPair
{
    std::string_view name;
    HTTPMethod method;
};

inline constexpr MethodPair METHOD_MAP[] = {
    {"GET", HTTPMethod::GET},
    {"POST", HTTPMethod::POST},
    {"PUT", HTTPMethod::PUT},
    {"DELETE", HTTPMethod::DELETE_},
};

constexpr HTTPMethod StringToMethod(std::string_view s)
{
  for (const MethodPair& p : METHOD_MAP)
    if (p.name == s)
      return p.method;
  return HTTPMethod::UNSUPPORTED;
}

constexpr std::string_view MethodToString(HTTPMethod m)
{
  const std::size_t idx = static_cast<std::size_t>(m);
  return (idx < (sizeof(METHOD_STR) / sizeof(METHOD_STR[0]))) ? METHOD_STR[idx] : "UNSUPPORTED";
}

#endif  // HTTPTYPES_HPP
