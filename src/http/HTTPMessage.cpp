/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPMessage.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 17:28:14 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/17 18:21:48 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPMessage.hpp"
#include "http/HTTPUtils.hpp"

#include <charconv>   // std::from_chars
#include <system_error> // std::errc
#include <cassert>

HTTPMessage::HTTPMessage(std::string ver, HTTPHeaders headers, std::string body)
    : version_(std::move(ver)), headers_(std::move(headers)), body_(std::move(body))
{
    for (const auto& [name, _] : headers_)
        assert(HTTPValidation::IsValidHeaderName(name));
}

/************************************************** Getter ***********************************************************/
std::string_view HTTPMessage::GetVersion(void) const
{
  return version_;
}

const HTTPHeaders& HTTPMessage::GetHeaders(void) const
{
  return headers_;
}

std::string_view HTTPMessage::GetHeader(std::string_view name) const
{
    auto it = headers_.find(HTTPUtils::ToLower(name));
    if (it == headers_.end())
      return {};
    return it->second;
}

const std::string& HTTPMessage::GetBody(void) const
{
  return body_;
}

/************************************************** Setter ***********************************************************/
void HTTPMessage::SetVersion(std::string ver)
{
 version_ = std::move(ver);
}
void HTTPMessage::SetBody(const std::string& body)
{
  body_ = body;
}
void HTTPMessage::SetHeader(std::string_view name, std::string_view value)
{
  headers_[HTTPUtils::ToLower(name)] = std::string(value);
}

/************************************************** Helper ***********************************************************/
//append with comma for “list headers”
void HTTPMessage::AddHeader(std::string_view name, std::string_view value)
{
    auto [it, inserted] = headers_.try_emplace(HTTPUtils::ToLower(name), std::string(value));
    if (!inserted)
    {
        it->second.append(", ");
        it->second.append(value);
    }
}

void HTTPMessage::AppendBody(std::string_view body)
{
  body_.append(body.data(), body.size());
}
void HTTPMessage::RemoveHeader(std::string_view name)
{
  headers_.erase(HTTPUtils::ToLower(name));
}

bool HTTPMessage::HasHeader(std::string_view name) const
{
  return headers_.find(HTTPUtils::ToLower(name)) != headers_.end();
}

// use std:::from_chars instead of std::stol as it wont throw exceptions
std::optional<std::size_t> HTTPMessage::GetContentLength(void) const
{
    auto it = headers_.find("content-length");
    if (it == headers_.end())
        return std::nullopt;
    std::string_view val = HTTPUtils::Trim(it->second);
    if (val.empty())
        return std::nullopt;
    std::size_t res{};
    const char* first = val.data();
    const char* last  = val.data() + val.size();
    auto[ptr, ec] = std::from_chars(first, last, res, 10);
    // ec != std::errc() => invalid or out of range
    // ptr != last       => trailing junk like "123abc"
    if (ec != std::errc() || ptr != last)
        return std::nullopt;
    return res;
}

bool HTTPMessage::IsChunked(void) const
{
  auto it = headers_.find("transfer-encoding");
  if (it == headers_.end())
    return false;
  return HTTPUtils::ToLower(it->second).find("chunked") != std::string::npos;
}
