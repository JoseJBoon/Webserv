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

std::string trim(const std::string& str);
std::string toLower(std::string str);

bool hasHeader(const HTTPHeaders&, const std::string& name);
std::string_view getHeader(const HTTPHeaders&, const std::string& name);
void setHeader(HTTPHeaders&, const std::string& key, const std::string& val);

size_t getContentLength(const HTTPHeaders&);
bool isChunked(const HTTPHeaders&);

#endif


