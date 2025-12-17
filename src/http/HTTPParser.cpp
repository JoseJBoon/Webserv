/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/09 17:14:02 by bewong            #+#    #+#             */
/*   Updated: 2025/12/17 12:40:21 by bewong           ###   ########.fr       */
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

/************************************************** Helper ***********************************************************/

static size_t  FindCrlf(const std::string& str, size_t pos)
{
  return str.find(HTTP_CRLF, pos);
}

static bool IsHex(char c)
{
  return std::isxdigit(static_cast<unsigned char>(c)) != 0;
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

namespace
{
  struct TargetParts
  {
    std::string_view uri;
    std::string_view query;
  };

  TargetParts SplitTarget(std::string_view target)
  {
    TargetParts out{target, {}};
    size_t q = target.find('?');
    if (q != std::string_view::npos)
    {
      out.uri = target.substr(0, q);
      out.query = target.substr(q + 1);
    }
    return out;
  }
}

/************************************************** Getter ***********************************************************/

const HTTPRequest& HTTPParser::GetRequest(void) const
{
    return req_;
}

HTTPParser::State HTTPParser::GetState(void) const
{
    return state_;
}

void HTTPParser::Reset(void)
{
  req_ = HTTPRequest();
  state_ = State::StartLine;
  buffer_.clear();
  pos_ = 0;
  contentLength_ = 0;
  bodyRead_= 0;
  chunkSize_ = 0;
}
HTTPRequest HTTPParser::TakeRequest(void)
{
  HTTPRequest req = std::move(req_);
  state_ = State::Done;
  return req;
}

/************************************************ Validation *********************************************************/

bool HTTPParser::IsComplete(void) const
{
  return state_ == State::Done || state_ == State::Error;
}

bool HTTPParser::HasError(void) const
{
    return state_ == State::Error;
}

/************************************************** Parser ***********************************************************/

// METHOD REQUEST_URI HTTP/VERSION\r\n
// GET http://example.com?foo HTTP/1.1
/*Servers ought to be cautious about depending on URI lengths
      above 255 bytes, because some older client or proxy
      implementations might not properly support these lengths*/
bool HTTPParser::ParseStartLine(void)
{
  const size_t lineEnd = FindCrlf(buffer_, pos_);
  if (lineEnd == std::string::npos)
    return false;

  size_t i = pos_;
  pos_ = lineEnd + 2;
  size_t mBegin, mEnd, tBegin, tEnd;

  if (!ReadTokenSP(buffer_, i, lineEnd, mBegin, mEnd)
    || !ReadTokenSP(buffer_, i, lineEnd, tBegin, tEnd)
    || i >= lineEnd)
  {
    state_ = State::Error;
    return true;
  }

  std::string_view method(buffer_.data() + mBegin, mEnd - mBegin);
  std::string_view target(buffer_.data() + tBegin, tEnd - tBegin);
  std::string_view version(buffer_.data() + i, lineEnd - i);

  if (version != "HTTP/1.1")
  {
    state_ = State::Error;
    return true;
  }
  auto parts = SplitTarget(target);

  req_.SetMethod(method);
  req_.SetTarget(target);
  req_.SetUri(parts.uri);
  req_.SetQuery(parts.query);
  req_.SetVersion(version);

  state_ = State::Headers;
  return true;

}

// Header-Name: value\r\n
// Host: example.com
// Content-Type: text/html
// Content-Length: 42
bool HTTPParser::ParseHeaders(void)
{
  const size_t lineEnd = FindCrlf(buffer_, pos_);
  if (lineEnd == std::string::npos)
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
