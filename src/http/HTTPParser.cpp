/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/09 17:14:02 by bewong            #+#    #+#             */
/*   Updated: 2025/12/14 14:14:13 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPParser.hpp"

#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPTypes.hpp"
#include "http/HTTPUtils.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#include "Logger.hpp"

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
  state_ = START_LINE;
  buffer_.clear();
  pos_ = 0;
}

bool HTTPParser::Parse(const std::string& rawData)
{
  buffer_.append(rawData);
  return Parse(std::string_view(buffer_));
}

bool HTTPParser::Parse(std::string_view)
{
  bool progressed = true;
  while (progressed && !IsComplete())
  {
    switch (state_)
    {
      case START_LINE:
        progressed = ParseStartLine();
        break;
      case HEADERS:
        progressed = ParseHeaders();
        break;
      case BODY:
        progressed = ParseBody();
        break;
      case CHUNKED:
        progressed = ParseChunked();
        break;
      case DONE:
        break;
      default:
        return false;
    }
  }
  return IsComplete();
}

HTTPRequest HTTPParser::GetRequest(void) const
{
  return req_;
}

HTTPResponse HTTPParser::GetResponse(void) const
{
  return HTTPResponse();
}

HTTPRequest HTTPParser::TakeRequest(void)
{
  HTTPRequest req = req_;
  Reset();
  return req;
}
//
// METHOD REQUEST_URI HTTP/VERSION\r\n
// GET /index.html HTTP/1.1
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
