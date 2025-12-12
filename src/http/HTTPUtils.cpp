/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPUtils.cpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 13:31:19 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/09 13:31:19 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPUtils.hpp"

#include <sys/stat.h>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

#include "Logger.hpp"
#include "http/HTTPTypes.hpp"

//  A-Z, a-z, 0-9 and - _ . ~ do not need encoding
// eg input "hello world?test=1&value=2" -> output "hello%20world%3Ftest%3D1%26value%3D2"
std::string URLEncode(const std::string& str)
{
  std::ostringstream oss;
  oss << std::uppercase;

  for (unsigned char c : str)
  {
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
      oss << c;
    else
      oss << '%' << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
  }
  return oss.str();
}

std::string URLDecode(const std::string& str)
{
  std::string result;
  result.reserve(str.size());

  for (int i = 0; i < static_cast<int>(str.size()); i++)
  {
    if (str[i] == '%' && i + 2 < (int)str.size())
    {
      if (std::isxdigit(str[i + 1]) && std::isxdigit(str[i + 2]))
      {
        int value = 0;
        std::istringstream(str.substr(i + 1, 2)) >> std::hex >> value;
        result += static_cast<char>(value);
        i += 2;
        continue;
      }
    }
    if (str[i] == '+')  // convert + to space
      result += ' ';
    else
      result += str[i];
  }
  return result;
}

// if no . in the path, return default MIME type application/octet-stream
std::string GetMimeType(const std::string& path)
{
  static const std::unordered_map<std::string, std::string> mimeTypes = {
      // decide what we handle, remove some of them
      {"html", "text/html"},        {"htm", "text/html"},
      {"css", "text/css"},          {"js", "application/javascript"},
      {"json", "application/json"}, {"png", "image/png"},
      {"jpg", "image/jpeg"},        {"jpeg", "image/jpeg"},
      {"gif", "image/gif"},         {"ico", "image/x-icon"},
      {"svg", "image/svg+xml"},     {"pdf", "application/pdf"},
      {"txt", "text/plain"},        {"xml", "application/xml"}};

  constexpr const char* DEFAULT_MIME = "application/octet-stream";
  size_t dot = path.find_last_of('.');
  if (dot == std::string::npos)
    return DEFAULT_MIME;
  std::string ext = path.substr(dot + 1);
  std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
  auto it = mimeTypes.find(ext);
  return ((it != mimeTypes.end()) ? it->second : DEFAULT_MIME);
}

// RFC 7231 Section 7.1.1.1 Date, Last-Modified, Expires eg Sun, 06 Nov 1994 08:49:37 GMT
std::string GetDate(void)
{
  using sclock = std::chrono::system_clock;
  auto now = sclock::now();
  std::time_t t = sclock::to_time_t(now);

  std::tm tm{};
  gmtime_r(&t, &tm);

  char buf[64];
  if (strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", &tm) > 0)
    return std::string(buf);
  Logger::Log(LogLevel::ERROR, "strftime exceeded buffer size");
  return "";
}

// MakeChunk("Hello") → "5\r\nHello\r\n"
std::string MakeChunk(const std::string& data)
{
  std::ostringstream oss;
  // check out if there is better way e.g append()
  oss << std::hex << data.size() << "\r\n" << data << "\r\n";
  return oss.str();
}

// MakeLastChunk creates the final chunk in a chunked transfer.
// Returns "0\r\n\r\n":
// - "0" for zero-length chunk (no more data)
// - "\r\n" end of chunk size
// - "\r\n" end of final chunk (empty trailer)
std::string MakeLastChunk(void)
{
  return "0\r\n\r\n";
}

void SetHeader(HTTPHeaders& headers, const std::string& name, const std::string& value)
{
  headers[name] = value;
}

std::string_view HetHeader(const HTTPHeaders& headers, const std::string& name)
{
  auto it = headers.find(name);
  return (it != headers.end() ? it->second : " ");
}

bool HasHeader(const HTTPHeaders& headers, const std::string& name)
{
  return (headers.find(name) != headers.end());
}

std::string Trim(const std::string& str)
{
  size_t start = str.find_first_not_of(HTTP_WHITESPACE);
  if (start == std::string::npos)
    return "";
  size_t end = str.find_last_not_of(HTTP_WHITESPACE);
  return (start == end ? std::string() : str.substr(start, end - start + 1));
}

std::string ToLower(std::string str)
{
  (void)str;
  return "hello";
}

HTTPResponse MakeErrorResponse(int code, const std::string& message)
{
  (void)code;
  (void)message;
  return HTTPResponse();
}

HTTPResponse MakeFileResponse(const std::string& filepath)
{
  (void)filepath;
  return HTTPResponse();

}

size_t GetContentLength(const HTTPHeaders&)
{
  return 0;
}

bool IsChunked(const HTTPHeaders&)
{
 return false;
}
