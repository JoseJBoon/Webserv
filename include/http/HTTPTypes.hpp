/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPTypes.hpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/11 14:54:12 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/11 18:32:22 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPTYPES_HPP
#define HTTPTYPES_HPP

#include <cstdint>
#include <string>
#include <unordered_map>

using HTTPHeaders = std::unordered_map<std::string, std::string>;

constexpr const char HTTP_CRLF[] = "\r\n";
constexpr const char HTTP_WHITESPACE[] = " \t\v\r\n";
constexpr const char HTTP_VERSION[] = "HTTP/1.1";
constexpr const char SERVER_NAME[] = "Webserv/1.0";

// Method enum

enum class HTTPMethod : uint8_t
{
  GET,
  POST,
  PUT,
  DELETE,
  UNSUPPORT
};

inline HTTPMethod StringToMethod(std::string_view method)
{
  if (method == "GET")
    return HTTPMethod::GET;
  if (method == "POST")
    return HTTPMethod::POST;
  if (method == "PUT")
    return HTTPMethod::PUT;
  if (method == "DELETE")
    return HTTPMethod::DELETE;
  return HTTPMethod::UNSUPPORT;
}

// Convert HTTPMethod to string
constexpr const char* MethodToString(HTTPMethod method)
{
  switch (method)
  {
    case HTTPMethod::GET:
      return "GET";
    case HTTPMethod::POST:
      return "POST";
    case HTTPMethod::PUT:
      return "PUT";
    case HTTPMethod::DELETE:
      return "DELETE";
    default:
      return "UNSUPPORT";
  }
}

// Common base
struct HTTPMessage
{
    std::string version = HTTP_VERSION;
    HTTPHeaders headers;
    std::string body;
};

// Request
struct HTTPRequest : public HTTPMessage
{
    std::string method;
    std::string uri;
    std::string query;
    bool isComplete = false;
};

// Response
struct HTTPResponse : public HTTPMessage
{
    int statusCode = 200;
    std::string reason = "OK";
};

#endif
