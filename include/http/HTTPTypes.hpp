/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPTypes.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/11 14:54:12 by bewong            #+#    #+#             */
/*   Updated: 2025/12/12 14:08:56 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPTYPES_HPP
#define HTTPTYPES_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

using HTTPHeaders = std::unordered_map<std::string, std::string>;

constexpr std::string_view HTTP_CRLF = "\r\n";
constexpr std::string_view HTTP_WHITESPACE = " \t\v\r\n";
inline constexpr const char HTTP_VERSION[] = "HTTP/1.1";
constexpr std::string_view SERVER_NAME = "Webserv/1.0";

enum class HTTPMethod : uint8_t
{
  GET,
  POST,
  PUT,
  DELETE,
  UNSUPPORT
};

constexpr std::string_view METHOD_STR[] = {"GET", "POST", "PUT", "DELETE", "UNSUPPORT"};

struct MethodPair
{
    std::string_view name;
    HTTPMethod method;
};

constexpr MethodPair METHOD_MAP[] = {
    {"GET", HTTPMethod::GET},
    {"POST", HTTPMethod::POST},
    {"PUT", HTTPMethod::PUT},
    {"DELETE", HTTPMethod::DELETE},
};

constexpr HTTPMethod StringToMethod(std::string_view s)
{
  for (auto& p : METHOD_MAP)
    if (p.name == s)
      return p.method;
  return HTTPMethod::UNSUPPORT;
}

constexpr std::string_view MethodToString(HTTPMethod m)
{
  return METHOD_STR[static_cast<size_t>(m)];
}

#endif
