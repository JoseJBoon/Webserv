/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPMessager.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:29:51 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/02 15:29:51 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPMESSAGER_HPP
#define HTTPMESSAGER_HPP

#include <string>
#include <string_view>
#include <unordered_map>

using HTTPHeaders = std::unordered_map<std::string, std::string>; //HTTP headers are case-insensitive

// HTTP constants
constexpr const char HTTP_CRLF[] = "\r\n";
constexpr const char HTTP_WHITESPACE[] = " \t\v\r\n";
constexpr const char HTTP_VERSION[] = "HTTP/1.1";
constexpr const char SERVER_NAME[] = "Webserv/1.0";
// HTTP Methods
enum class HTTPMethod : uint8_t
{
  GET,
  POST,
  PUT,
  DELETE,
  UNKNOWN
};

inline HTTPMethod stringToMethod(std::string_view method)
{
  if (method == "GET")
    return HTTPMethod::GET;
  if (method == "POST")
    return HTTPMethod::POST;
  if (method == "PUT")
    return HTTPMethod::PUT;
  if (method == "DELETE")
    return HTTPMethod::DELETE;
  return HTTPMethod::UNKNOWN;
}

// Convert HTTPMethod to string
constexpr const char* methodToString(HTTPMethod method)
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
      return "UNKNOWN";
  }
}

struct HTTPRequest
{
    std::string method;
    std::string uri;
    std::string version = "HTTP/1.1";
    HTTPHeaders header;
    std::string body;
    std::string query;
    bool isComplete = false;

    constexpr static std::string_view CONTENT_LENGTH = "Content-Length";
    constexpr static std::string_view TRANSFER_ENCODE = "Transfer-Encoding";
    constexpr static std::string_view HOST = "Host";
};

struct HTTPResponse
{
    std::string version = "HTTP/1.1";
    int statusCode = 200;
    std::string status = "OK";
    HTTPHeaders headers;
    std::string body;

    constexpr static std::string_view CONTENT_TYPE = "Content-Type";
    constexpr static std::string_view CONTENT_LENGTH = "Content-Length";
    constexpr static std::string_view SERVER = "Server";
};

void setHeader(HTTPHeaders& headers, const std::string& name, const std::string& value);
std::string getHeader(const HTTPHeaders& headers, const std::string& name);
bool hasHeader(const HTTPHeaders& headers, const std::string& name);

#endif  // HTTPMESSAGER_HPP_
