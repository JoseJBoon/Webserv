/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPValidator.cpp                                  :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/13 19:07:39 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/13 19:07:39 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPValidator.hpp"

#include "string.hpp"

namespace
{
  bool SplitCommaTokens(std::string_view v, std::vector<std::string>& out)
  {
    std::size_t pos = 0;

    while (pos < v.size())
    {
      const std::size_t start = pos;
      while (pos < v.size() && v[pos] != ',')
        ++pos;
      auto token = String::ToLower(String::Trim(v.substr(start, pos - start)));
      if (token.empty())
        return false;
      out.push_back(token);
      if (pos == v.size() - 1 && v[pos] == ',')
        return false;
      if (pos < v.size() && v[pos] == ',')
        ++pos;
    }

    return true;
  }
}  // namespace

ValidationResult ValidateStartLine(const HTTPRequest& req)
{
  if (!HTTP::validate::IsValidVersion(req.GetVersion()))
    return ValidationResult::VersionNotSupported;
  if (!HTTP::validate::IsValidMethod(req.GetMethodString()))
    return ValidationResult::NotImplemented;
  if (!HTTP::validate::IsValidTarget(req.GetMethodString(), req.GetTarget()))
    return ValidationResult::BadRequest;
  return ValidationResult::OK;
}

ValidationResult ValidateHeader(const HTTPRequest& req)
{
  if (req.GetHeaderValueCountOf("host") != 1)
    return ValidationResult::BadRequest;

  for (const auto& [name, values] : req.Headers())
  {
    if (!HTTP::validate::IsValidHeaderName(name))
      return ValidationResult::BadRequest;
    if (name == "cookie")
    {
      if (values.size() != 1)
        return ValidationResult::BadRequest;

      if (!HTTP::validate::IsValidHeaderValue(values[0]))
        return ValidationResult::BadRequest;

      continue;
    }

    for (const auto& value : values)
    {
      if (!HTTP::validate::IsValidHeaderValue(value))
        return ValidationResult::BadRequest;
    }
  }

  return ValidationResult::OK;
}

/*
    Handles multiple headers
    Handles comma-separated values
    Rejects unsupported encodings
*/
ValidationResult ValidateTransferEncoding(const HTTPRequest& req)
{
  auto vals = req.GetHeaderValuesOf("transfer-encoding");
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

  if (tokens.size() != 1)
    return ValidationResult::BadRequest;

  if (tokens[0] != "chunked")
    return ValidationResult::NotImplemented;
  return ValidationResult::OK;
}

// may appear multiple times, but only if all values are identical
ValidationResult ValidateContentLength(const HTTPRequest& req)
{
  auto teVals = req.GetHeaderValuesOf("transfer-encoding");
  const bool has_te = (teVals && !teVals->empty());

  auto clVals = req.GetHeaderValuesOf("content-length");
  const bool has_cl = (clVals && !clVals->empty());

  if (has_te && has_cl)
    return ValidationResult::BadRequest;
  if (!has_cl)
    return ValidationResult::OK;
  std::optional<std::size_t> first;
  for (const std::string& v : *clVals)
  {
    if (v.empty())
      return ValidationResult::BadRequest;
    if (v[0] == '+' || v[0] == '-')
      return ValidationResult::BadRequest;
    std::size_t n = 0;
    if (!String::ConvertToNumber(v, n, 10))
      return ValidationResult::BadRequest;
    if (!first)
      first = n;
    else if (*first != n)
      return ValidationResult::BadRequest;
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
