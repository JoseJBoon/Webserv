/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpMessager.hpp                                   :+:    :+:            */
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

using HttpHeaders = std::unordered_map<std::string, std::string>;

// HTTP constants
constexpr const char HTTP_CRLF[] = "\r\n";
constexpr const char HTTP_VERSION[] = "HTTP/1.1";
constexpr const char SERVER_NAME[] = "Webserv/1.0";

// HTTP Methods
enum class HttpMethod : uint8_t
{
  GET,
  POST,
  PUT,
  DELETE,
  UNKNOWN
};

static_assert(static_cast<int>(HttpMethod::GET) == 0, "HttpMethod enum changed!");
static_assert(static_cast<int>(HttpMethod::POST) == 1, "HttpMethod enum changed!");
static_assert(static_cast<int>(HttpMethod::PUT) == 2, "HttpMethod enum changed!");
static_assert(static_cast<int>(HttpMethod::DELETE) == 3, "HttpMethod enum changed!");
static_assert(static_cast<int>(HttpMethod::UNKNOWN) == 4, "HttpMethod enum changed!");
static_assert(sizeof(HttpMethod) == 1, "HttpMethod should remain uint8_t-sized");

inline HttpMethod stringToMethod(std::string_view method)
{
  if (method == "GET")
    return HttpMethod::GET;
  if (method == "POST")
    return HttpMethod::POST;
  if (method == "PUT")
    return HttpMethod::PUT;
  if (method == "DELETE")
    return HttpMethod::DELETE;
  return HttpMethod::UNKNOWN;
}

// Convert HttpMethod to string
constexpr const char* methodToString(HttpMethod method)
{
  switch (method)
  {
    case HttpMethod::GET:
      return "GET";
    case HttpMethod::POST:
      return "POST";
    case HttpMethod::PUT:
      return "PUT";
    case HttpMethod::DELETE:
      return "DELETE";
    default:
      return "UNKNOWN";
  }
}

struct HttpRequest
{
    std::string method;
    std::string uri;
    std::string version = "HTTP/1.1";
    HttpHeaders header;
    std::string body;
    std::string query;
    bool isComplete = false;

    constexpr static std::string_view CONTENT_LENGTH = "Content-Length";
    constexpr static std::string_view TRANSFER_ENCODE = "Transfer-Encoding";
    constexpr static std::string_view HOST = "Host";
};

struct HttpResponse
{
    std::string version = "HTTP/1.1";
    int statusCode = 200;
    std::string status = "OK";
    HttpHeaders headers;
    std::string body;

    constexpr static std::string_view CONTENT_TYPE = "Content-Type";
    constexpr static std::string_view CONTENT_LENGTH = "Content-Length";
    constexpr static std::string_view SERVER = "Server";
};

void setHeader(HttpHeaders& headers, const std::string& name, const std::string& value);
std::string getHeader(const HttpHeaders& headers, const std::string& name);
bool hasHeader(const HttpHeaders& headers, const std::string& name);

#endif  // HTTPMESSAGER_HPP_
