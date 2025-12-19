/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPTypes.hpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/11 14:54:12 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/19 10:42:02 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPTYPES_HPP
#define HTTPTYPES_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace HTTP{
	
using Headers = std::unordered_map<std::string, std::string>;

inline constexpr std::string_view CRLF = "\r\n";
inline constexpr std::string_view WHITESPACE = " \t\v\r\n";
inline constexpr const char VERSION[] = "HTTP/1.1";
inline constexpr std::string_view SERVER_NAME = "Webserv/1.0";

enum class Method : std::uint8_t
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
    Method method;
};

inline constexpr MethodPair METHOD_MAP[] = {
    {"GET", Method::GET},
    {"POST", Method::POST},
    {"PUT", Method::PUT},
    {"DELETE", Method::DELETE_},
};

constexpr Method StringToMethod(std::string_view s)
{
  for (const MethodPair& p : METHOD_MAP)
    if (p.name == s)
      return p.method;
  return Method::UNSUPPORTED;
}

constexpr std::string_view MethodToString(Method m)
{
  const std::size_t idx = static_cast<std::size_t>(m);
  return (idx < (sizeof(METHOD_STR) / sizeof(METHOD_STR[0]))) ? METHOD_STR[idx] : "UNSUPPORTED";
}
}
#endif  // HTTPTYPES_HPP
