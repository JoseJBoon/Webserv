/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPValidator.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/05 13:48:15 by bewong            #+#    #+#             */
/*   Updated: 2026/01/05 13:48:15 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPValidator.hpp"

#include <charconv>
#include <iostream>

#include "http/HTTPMessage.hpp"
#include "http/HTTPUtils.hpp"
#include "string.hpp"

namespace
{
  bool SplitCommaTokens(std::string_view v, std::vector<std::string>& out)
  {
    std::size_t pos = 0;

    while (pos < v.size())
    {
      while (pos < v.size() && std::isspace(static_cast<unsigned char>(v[pos])))
        ++pos;
      std::size_t start = pos;
      while (pos < v.size() && v[pos] != ',')
        ++pos;
      auto token = String::ToLower(String::Trim(std::string_view(v.data() + start, pos - start)));
      if (token.empty())
        return false;
      out.push_back(token);
      if (pos < v.size() && v[pos] == ',')
        ++pos;
    }
    return true;
  }

}  // namespace

ValidationResult ValidateStartLine(const HTTPRequest& req)
{
  if (!HTTP::validate::Version(req.GetVersion()))
    return ValidationResult::VersionNotSupported;      // 505
  if (!HTTP::validate::Method(req.GetMethodString()))  // TODO: check Method-target rules
    return ValidationResult::NotImplemented;           // 501
  if (!HTTP::validate::Target(req.GetMethodString(), req.GetTarget()))
    return ValidationResult::BadRequest;  // 400
  return ValidationResult::OK;
}

// TODO: didnt reinforce the rule on multiple set-cookie headers
ValidationResult ValidateHeader(const HTTPRequest& req)
{
  // HTTP/1.1 requires exactly ONE Host header
  if (req.GetVersion() == HTTP::kVERSION)
  {
    if (req.HeaderCount("host") != 1)
      return ValidationResult::BadRequest;
  }

  for (const auto& [name, values] : req.Headers())
  {
    if (!HTTP::validate::HeaderName(name))
      return ValidationResult::BadRequest;
    if (name == "set-cookie")
    {
      for (const auto& value : values)
      {
        if (!HTTP::validate::HeaderValue(value))
          return ValidationResult::BadRequest;
      }
      continue;
    }
    for (const auto& value : values)
    {
      if (!HTTP::validate::HeaderValue(value))
        return ValidationResult::BadRequest;
    }
  }

  return ValidationResult::OK;
}

/*
    Handles multiple headers
    Handles comma-separated values
    Enforces “chunked last”
    Rejects unsupported encodings
*/
ValidationResult ValidateTransferEncoding(const HTTPRequest& req)
{
  auto vals = req.GetHeaders("transfer-encoding");
  if (!vals)
    return ValidationResult::OK;

  std::vector<std::string> tokens;

  for (const auto& v : *vals)
  {
    if (!SplitCommaTokens(v, tokens))
      return ValidationResult::BadRequest;
  }

  if (tokens.empty())
    return ValidationResult::BadRequest;
  for (std::size_t i = 0; i < tokens.size(); ++i)
  {
    if (tokens[i] != "chunked")
      return ValidationResult::BadRequest;
    if (i + 1 != tokens.size())
      return ValidationResult::BadRequest;
  }
  return ValidationResult::OK;
}

// may appear multiple times, but only if all values are identical
ValidationResult ValidateContentLength(const HTTPRequest& req)
{
  auto teVals = req.GetHeaders("transfer-encoding");
  const bool has_te = (teVals && !teVals->empty());

  auto clVals = req.GetHeaders("content-length");
  const bool has_cl = (clVals && !clVals->empty());

  // If Transfer-Encoding exists, Content-Length MUST NOT
  if (has_te && has_cl)
    return ValidationResult::BadRequest;
  // No Content-Length → OK
  if (!has_cl)
    return ValidationResult::OK;
  // Parse and validate Content-Length values (allow repeated identical values)
  std::optional<std::size_t> first;
  for (const std::string& v : *clVals)
  {
    if (v.empty())
      return ValidationResult::BadRequest;
    if (v[0] == '+' || v[0] == '-')
      return ValidationResult::BadRequest;
    std::size_t n = 0;
    auto [ptr, ec] = std::from_chars(v.data(), v.data() + v.size(), n, 10);
    if (ec != std::errc{} || ptr != v.data() + v.size())
      return ValidationResult::BadRequest;
    if (!first)
      first = n;
    else if (*first != n)
      return ValidationResult::BadRequest;  // mismatched duplicates
  }
  if (*first > HTTP::kMaxBodySize)
    return ValidationResult::PayloadTooLarge;
  return ValidationResult::OK;
}

ValidationResult ValidateRequest(const HTTPRequest& req)
{
  if (auto r = ValidateStartLine(req); r != ValidationResult::OK)
    return r;
  if (auto r = ValidateHeader(req); r != ValidationResult::OK)
    return r;
  if (auto r = ValidateTransferEncoding(req); r != ValidationResult::OK)
    return r;
  if (auto r = ValidateContentLength(req); r != ValidationResult::OK)
    return r;
  return ValidationResult::OK;
}
