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

#include <iostream>

#include "http/HTTPUtils.hpp"


ValidationResult ValidateRequest(const HTTPRequest& req)
{
  const bool has_content_length = req.GetContentLength().has_value();
  const bool is_chunked = req.IsChunked();

  if (!HTTP::validate::Version(req.GetVersion()))
    return ValidationResult::BadRequest;

  if (!HTTP::validate::Method(req.GetMethodString()))
    return ValidationResult::NotImplemented;

  if (!HTTP::validate::Target(req.GetMethodString(), req.GetTarget()))
    return ValidationResult::BadRequest;

  if (has_content_length && is_chunked)
    return ValidationResult::BadRequest;
  // HTTP/1.1 requires Host
  if (req.GetHost().empty())
    return ValidationResult::BadRequest;

  // Header names
  for (const auto& [name, value] : req.Headers())
  {
    if (!HTTP::validate::HeaderName(name))
      return ValidationResult::BadRequest;
  }

  // Body size
  if (auto len = req.GetContentLength())
  {
    if (*len > HTTP::kMaxBodySize)
      return ValidationResult::PayloadTooLarge;
  }

  return ValidationResult::OK;
}
