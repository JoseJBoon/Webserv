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
#include "http/HTTPUtils.hpp"

#include <iostream>

ValidationResult ValidateRequest(const HTTPRequest& req)
{
    const bool has_content_length = req.GetContentLength().has_value();
    const bool is_chunked = req.IsChunked();

    if (!HTTP::validate::Version(req.GetVersion()))
    {
        std::cerr << "Invalid version: [" << req.GetVersion() << "]\n";
        return ValidationResult::BadRequest;
    }

    if (!HTTP::validate::Method(req.GetMethodString()))
    {
        std::cerr << "Invalid method: [" << req.GetMethodString() << "]\n";
        return ValidationResult::NotImplemented;
    }
        // return ValidationResult::NotImplemented;

    if (!HTTP::validate::Target(req.GetMethodString(), req.GetTarget()))
    {
        std::cerr << "Invalid target: [" << req.GetTarget() << "]\n";
        return ValidationResult::BadRequest;
    }

    if (has_content_length && is_chunked)
        return ValidationResult::BadRequest;
    // HTTP/1.1 requires Host
    if (req.GetHost().empty())
    {
        std::cerr << "Missing Host header\n";
        return ValidationResult::BadRequest;
    }

    // Header names
    for (const auto& [name, value] : req.Headers())
    {
        if (!HTTP::validate::HeaderName(name))
        {
            std::cerr << "Invalid header name: [" << name << "]\n";
            return ValidationResult::BadRequest;
        }
    }

    // Body size
    if (auto len = req.GetContentLength())
    {
        if (*len > HTTP::kMaxBodySize)
        {
            std::cerr << "Body too large: [" << *len << "]\n";
            return ValidationResult::PayloadTooLarge;
        }
    }

    return ValidationResult::OK;
}
