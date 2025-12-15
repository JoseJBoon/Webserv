/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPMessage.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 17:28:14 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/15 10:12:30 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPMessage.hpp"

#include <string>

HTTPMessage::HTTPMessage(std::string ver, HTTPHeaders headers, std::string body)
    : version_(std::move(ver)), headers_(std::move(headers)), body_(std::move(body))
{
}

const std::string& HTTPMessage::GetVersion(void) const
{
  return version_;
}

const HTTPHeaders& HTTPMessage::GetHeaders(void) const
{
  return headers_;
}

std::string HTTPMessage::GetHeader(const std::string& name) const
{
  return headers_.at(name);
}

const std::string& HTTPMessage::GetBody(void) const
{
  return body_;
}

void HTTPMessage::SetVersion(const std::string& ver)
{
  version_ = ver;
}
void HTTPMessage::SetBody(const std::string& body)
{
  body_ = body;
}
void HTTPMessage::SetHeader(const std::string& name, const std::string& value)
{
  headers_[name] = value;
}
void HTTPMessage::AddHeader(const std::string& name, const std::string& value)
{
  headers_.insert({name, value});
}
void HTTPMessage::RemoveHeader(const std::string& name)
{
  auto it = headers_.find(name);
  if (it != headers_.end())
    headers_.erase(it);
}

bool HTTPMessage::HasHeader(const std::string& name) const
{
  if (headers_.find(name) != headers_.end())
    return true;
  return false;
}
