/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPParser.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 17:14:02 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/15 14:23:57 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPParser.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>

#include "Logger.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPTypes.hpp"
#include "http/HTTPUtils.hpp"

// static size_t  FindCrlf(const std::string& str, size_t pos)
// {
//   return str.find(HTTP_CRLF, pos);
// }

// static bool IsHex(char c)
// {
//   return std::isxdigit(static_cast<unsigned char>(c)) != 0;
// }
void HTTPParser::Reset(void)
{
  req_ = HTTPRequest();
  state_ = State::StartLine;
  buffer_.clear();
  pos_ = 0;
}

bool HTTPParser::Parse(std::string_view data)
{
  buffer_.append(data);
  return Parse(std::string_view(buffer_));
}

bool HTTPParser::Parse(std::string_view)
{
  bool progressed = true;
  while (progressed && !IsComplete())
  {
    switch (state_)
    {
      case State::StartLine:
        progressed = ParseStartLine();
        break;
      case State::Headers:
        progressed = ParseHeaders();
        break;
      case State::Body:
        progressed = ParseBody();
        break;
      case State::Chunked:
        progressed = ParseChunked();
        break;
      case State::Done:
        break;
      default:
        return false;
    }
  }
  return IsComplete();
}

const HTTPRequest& HTTPParser::GetRequest(void) const
{
  return req_;
}

HTTPParser::State HTTPParser::GetState(void) const
{
  return state_;
}

HTTPRequest HTTPParser::TakeRequest(void)
{
  HTTPRequest req = req_;
  Reset();
  return req;
}

// METHOD REQUEST_URI HTTP/VERSION\r\n
// GET /index.html HTTP/1.1
/*Servers ought to be cautious about depending on URI lengths
      above 255 bytes, because some older client or proxy
      implementations might not properly support these lengths*/
bool HTTPParser::ParseStartLine(void)
{
  return false;
}

// Header-Name: value\r\n
// Host: example.com
//  Content-Type: text/html
//  Content-Length: 42
bool HTTPParser::ParseHeaders(void)
{
  return false;
}

bool HTTPParser::ParseBody(void)
{
  return false;
}

bool HTTPParser::ParseChunked(void)
{
  return false;
}

bool HTTPParser::IsComplete(void) const
{
  return false;
}
