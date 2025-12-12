/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/09 17:14:02 by bewong            #+#    #+#             */
/*   Updated: 2025/12/12 14:12:44 by bewong           ###   ########.fr       */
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

bool HTTPParser::Parse(std::string_view /*data*/)
{
  return false;
}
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

// HTTPRequest HTTPParser::TakeRequest(void)
// {
  
// }
