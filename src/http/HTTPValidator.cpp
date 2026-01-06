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

ValidationResult ValidateStartLine(const HTTPRequest& req)
{
  if (!HTTP::validate::Version(req.GetVersion()))
    return ValidationResult::VersionNotSupported;  // 505
  if (!HTTP::validate::Method(req.GetMethodString())) // TODO: check Method-target rules
    return ValidationResult::NotImplemented;  // 501
  if (!HTTP::validate::Target(req.GetMethodString(), req.GetTarget()))
    return ValidationResult::BadRequest;  // 400
  return ValidationResult::OK;
}

// TODO: multiple set-cookie header is allowed
ValidationResult ValidateHeader(const HTTPRequest& req)
{
  if (req.GetVersion() == HTTP::VERSION && req.GetHost().empty())
    return ValidationResult::BadRequest;

  for (const auto& [name, value] : req.Headers())
  {
    if (!HTTP::validate::HeaderName(name))
      return ValidationResult::BadRequest;
  }

  return ValidationResult::OK;
}

// TODO: still need to check if multiple transfer encoding and value all the same or not
// TODO: the order of transfer-Encoding -> gzip, chunked
ValidationResult ValidateTransfer(const HTTPRequest& req)
{
  if (req.GetContentLength().has_value() && req.IsChunked())
    return ValidationResult::BadRequest;

  return ValidationResult::OK;
}

ValidationResult ValidateBody(const HTTPRequest& req)
{
  if (auto len = req.GetContentLength(); len && *len > HTTP::kMaxBodySize)
    return ValidationResult::PayloadTooLarge;

  return ValidationResult::OK;
}

ValidationResult ValidateRequest(const HTTPRequest& req)
{
  if (auto res = ValidateStartLine(req); res != ValidationResult::OK)
    return res;
  if (auto res = ValidateHeader(req); res != ValidationResult::OK)
    return res;
  if (auto res = ValidateTransfer(req); res != ValidationResult::OK)
    return res;
  if (auto res = ValidateBody(req); res != ValidationResult::OK)
    return res;
  return ValidationResult::OK;
}
