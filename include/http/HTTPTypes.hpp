/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPTypes.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/11 14:54:12 by bewong            #+#    #+#             */
/*   Updated: 2026/01/07 11:08:45 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPTYPES_HPP
#define HTTPTYPES_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace HTTP
{

  using Headers = std::unordered_map<std::string, std::vector<std::string>>;

  inline constexpr std::string_view CRLF = "\r\n";
  inline constexpr std::string_view WHITESPACE = " \t\v\r\n";
  inline constexpr const char VERSION[] = "HTTP/1.1";
  inline constexpr std::string_view SERVER_NAME = "Webserv/1.0";
  inline constexpr std::size_t kMaxRequestLine = 8000;      // METHOD + SP + TARGET + SP + VERSION
  inline constexpr std::size_t kMaxHeaderSize = 8192;       // All header lines combined
  inline constexpr std::size_t kMaxBodySize = 1024 * 1024;  // Message body
  inline constexpr std::string_view HTTP_TCHAR =
      "!#$%&'*+-.^_`|~"
      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
      "abcdefghijklmnopqrstuvwxyz"
      "0123456789";

  enum class Method : std::uint8_t
  {
    GET,
    POST,
    PUT,
    DELETE,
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
      {"DELETE", Method::DELETE},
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
}  // namespace HTTP
#endif  // HTTPTYPES_HPP
