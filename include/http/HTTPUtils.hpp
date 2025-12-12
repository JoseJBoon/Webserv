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
#include <string_view>
#include <cstddef>

struct HTTPResponse;
struct HTTPHeaders;

// URL encoding/decoding
std::string URLEncode(const std::string& str);
std::string URLDecode(const std::string& str);

// MIME type detection
std::string GetMimeType(const std::string& path);

// RFC-7231 date formatting (for Date header)
std::string GetDate(void);

// Chunked transfer encoding
std::string MakeChunk(const std::string& data);
std::string MakeLastChunk(void);

// Response helpers
HTTPResponse MakeErrorResponse(int code, const std::string& message);
HTTPResponse MakeFileResponse(const std::string& filepath);

std::string Trim(const std::string& str);
std::string ToLower(std::string str);

bool HasHeader(const HTTPHeaders&, const std::string& name);
std::string_view GetHeader(const HTTPHeaders&, const std::string& name);
void SetHeader(HTTPHeaders&, const std::string& key, const std::string& val);

size_t GetContentLength(const HTTPHeaders&);
bool IsChunked(const HTTPHeaders&);

#endif
