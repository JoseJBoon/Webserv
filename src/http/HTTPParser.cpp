/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPParser.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 17:14:02 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/12 12:28:57 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPParser.hpp"

#include <algorithm>
#include <sstream>
#include <string_view>
#include "Logger.hpp"

inline bool http_ends_with_crlf(const std::string& str)
{
  return (str.size() >= 2 && str[str.size() - 2] == '\r' && str[str.size() - 1] == '\n');
}

inline bool http_is_crlf_at(const std::string& str, size_t pos)
{
  return (pos + 1 < str.size() && str[pos] == '\r' && str[pos + 1] == '\n');
}

bool HTTPParser::Parse(std::string_view data) {}
// METHOD REQUEST_URI HTTP/VERSION\r\n
// GET /index.html HTTP/1.1
bool HTTPParser::ParseStartLine(void)
{
  for (size_t i = pos_; i + 1 < buffer_.size(); ++i)
  {
    if (http_is_crlf_at(buffer_, i))
    {
      std::string line = buffer_.substr(pos_, i - pos_);

      // Split line: METHOD URI VERSION
      size_t first_space = line.find(' ');
      size_t second_space = line.find(' ', first_space + 1);
      if (first_space == std::string::npos || second_space == std::string::npos)
      {
        Logger::Log(LogLevel::LDEBUG, "can't find first_ or second_ space");  // testing purpose
        return false;                                                         // Malformed start line
      }

      req_.method = line.substr(0, first_space);
      std::string uri_and_query = line.substr(first_space + 1, second_space - first_space - 1);
      req_.version = line.substr(second_space + 1);

      // Optional: split URI and query string
      size_t qpos = uri_and_query.find('?');
      if (qpos != std::string::npos)
      {
        req_.uri = uri_and_query.substr(0, qpos);
        req_.query = uri_and_query.substr(qpos + 1);
      }
      else
      {
        req_.uri = uri_and_query;
      }

      pos_ = i + 2;  // Move past CRLF
      state_ = HEADERS;
      return true;
    }
  }

  return false;  // Incomplete line
}

// Header-Name: value\r\n
// Host: example.com
//  Content-Type: text/html
//  Content-Length: 42
bool HTTPParser::ParseHeaders(void) {}

bool HTTPParser::ParseBody(void) {}

bool HTTPParser::ParseChunked(void) {}

bool HTTPParser::IsComplete(void) const {}

HTTPRequest HTTPParser::TakeRequest(void) {}
