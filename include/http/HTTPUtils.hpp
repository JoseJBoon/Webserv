/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPUtils.hpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:29:39 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/02 15:29:39 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPUTILS_HPP
#define HTTPUTILS_HPP

#include <string>
#include <unordered_map>
#include <filesystem>

#include "HTTPMessager.hpp"

// URL encoding/decoding
std::string UrlEncode(const std::string& str);
std::string UrlDecode(const std::string& str);

// MIME type detection
std::string GetMimeType(const std::string& path);

// RFC-7231 date formatting (for Date header)
std::string GetDate();

// Chunked transfer encoding
std::string MakeChunk(const std::string& data);
std::string MakeLastChunk();

// Response helpers
HTTPResponse MakeErrorResponse(int code, const std::string& message);
HTTPResponse MakeFileResponse(const std::string& filepath);

#endif
