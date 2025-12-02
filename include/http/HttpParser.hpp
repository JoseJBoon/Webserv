/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpParser.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:28:21 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/02 15:29:11 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPPARSER_HPP
#define HTTPPARSER_HPP

#include <string>

#include "HttpMessager.hpp"

struct ParserState
{
    enum State
    {
      StartLine,
      Headers,
      Body,
      ChunkSize,
      ChunkData,
      Complete,
      Error
    } state = StartLine;

    size_t contentLength = 0;
    size_t bodyBytesRead = 0;
    size_t chunkSize = 0;
    std::string currentHeader;
};

// Parse HTTP request from raw data
bool parseHttpRequest(HttpRequest& request, ParserState& state, const std::string& data);

// Serialize HTTP response to string
std::string serializeResponse(const HttpResponse& response);

#endif
