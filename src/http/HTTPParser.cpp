/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPParser.cpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 17:14:02 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/16 19:23:13 by bewong        ########   odam.nl         */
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
  HTTPRequest req = std::move(req_);
  Reset();
  return req;
}

static bool ReadTokenSP(const std::string& s, size_t& i, size_t end, size_t& tokBegin, size_t& tokEnd)
{
  if (i >= end)
    return false;

  tokBegin = i;
  size_t sp = s.find(' ', i);
  if (sp == std::string::npos || sp >= end)
    return false;

  tokEnd = sp;
  i = sp + 1;
  while (i < end && s[i] == ' ')
    ++i;  // skip extra spaces
  return (tokEnd > tokBegin);
}

// METHOD REQUEST_URI HTTP/VERSION\r\n
// GET /index.html HTTP/1.1
/*Servers ought to be cautious about depending on URI lengths
      above 255 bytes, because some older client or proxy
      implementations might not properly support these lengths*/
bool HTTPParser::ParseStartLine(void)
{
  const size_t lineEnd = buffer_.find(HTTP_CRLF, pos_);
  if (lineEnd == std::string::npos)
    return false;
  size_t i = pos_;
  pos_ = lineEnd + 2;
  size_t mBegin, mEnd, tBegin, tEnd;

  if (!ReadTokenSP(buffer_, i, lineEnd, mBegin, mEnd))
  {
    state_ = State::Error;
    return true;
  }
  if (!ReadTokenSP(buffer_, i, lineEnd, tBegin, tEnd))
  {
    state_ = State::Error;
    return true;
  }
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
  return state_ == State::Done || state_ == State::Error;
}



bool HTTPParser::Parse(std::string_view data)
{
  buffer_.append(data);
  bool progressed = false;

  while (true)
  {
    const State before = state_;
    switch (state_)
    {
      case State::StartLine:
        if (!ParseStartLine())
          return progressed;
        break;

      case State::Headers:
        if (!ParseHeaders())
          return progressed;
        break;

      case State::Body:
        if (!ParseBody())
          return progressed;
        break;

      case State::Chunked:
        if (!ParseChunked())
          return progressed;
        break;

      case State::Done:
      case State::Error:
        return true;
    }

    progressed = progressed || (state_ != before);
  }
}
