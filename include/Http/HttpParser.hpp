/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/02 10:37:30 by bewong            #+#    #+#             */
/*   Updated: 2025/12/02 10:37:30 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_PARSER_HPP
#define HTTP_PARSER_HPP

#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include <string>

// Request parsing
HttpRequest ParseRequest(const std::string& raw_request);

// Response serialization
std::string SerializeResponse(const HttpResponse& response);

// Internal helper functions
std::pair<std::string_view, std::string_view> SplitLine(std::string_view line);
HttpHeaders ParseHeaders(std::string_view headers);
std::string_view TrimWhitespace(std::string_view str);

#endif
