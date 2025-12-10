/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/09 17:14:02 by bewong            #+#    #+#             */
/*   Updated: 2025/12/10 19:38:13 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HTTPParser.hpp"

#include <algorithm>
#include <sstream>

#include "Logger.hpp"

static std::string trim(const std::string& str)
{
  size_t start = str.find_first_not_of(HTTP_WHITESPACE);
  if (start == std::string::npos)
    return "";
  size_t end = str.find_last_not_of(HTTP_WHITESPACE);
  return (start == end ? std::string() : str.substr(start, end - start + 1));
}

inline bool http_ends_with_crlf(const std::string& str)
{
  return (str.size() >= 2 && str[str.size() - 2] == '\r' && str[str.size() - 1] == '\n');
}

inline bool http_is_crlf_at(const std::string& str, size_t pos)
{
  return (pos + 1 < str.size() && str[pos] == '\r' && str[pos + 1] == '\n');
}
// METHOD REQUEST_URI HTTP/VERSION\r\n
// GET /index.html HTTP/1.1
static bool parseRequestLine(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{
  size_t end = buf.find(HTTP_CRLF, pos);
  if (end == std::string::npos)
  {
    Logger::Log(LogLevel::ERROR, "Incomplete request line - no CRLF found");
    return false;
  }
  std::string line = buf.substr(pos, end - pos);
  pos = end + 2;

  std::istringstream iss(line);
  std::string methodStr;

  if (!(iss >> methodStr >> req.uri >> req.version))
  {
    Logger::Log(LogLevel::ERROR, "Malformed request line: '{}'", line);
    return false;
  }
  req.method = stringToMethod(methodStr);
  if (req.method == HTTPMethod::UNKNOWN)
  {
    Logger::Log(LogLevel::ERROR, "Unknown HTTP method: '{}'", methodStr);
    return false;
  }

  if (req.version != HTTP_VERSION)
  {
    Logger::Log(LogLevel::ERROR, "Unsupported HTTP version: '{}'", req.version);
    return false;
  }
  return true;
}

// Header-Name: value\r\n
// Host: example.com
//  Content-Type: text/html
//  Content-Length: 42
static bool parserHeaderLine(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos) {}

// read exactly Content-Length bytes non chunked HTTP request
static bool parseFixedBodyChunk(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{
  if (state.contentLength == 0)
  {
    Logger::Log(LogLevel::ERROR, "Invalid content length: 0");
    return false;
  }

  // Check if we've already read the full content
  if (state.bodyBytesRead >= state.contentLength)
  {
    state.state = ParserState::Complete;
    return true;
  }
  size_t remaining = buf.size() - pos;
  if (remaining == 0)
  {
    Logger::Log(LogLevel::DEBUG, "No more data to read");
    return false;
  }
  size_t needed = state.contentLength - state.bodyBytesRead;
  // Determine how many bytes we can take (minimum of available and needed)
  size_t take = std::min(remaining, needed);
  req.body.append(buf, pos, take);
  // Update positions and counters
  pos += take;
  state.bodyBytesRead += take;
  // Check if we've read the entire body
  if (state.bodyBytesRead >= state.contentLength)
    state.state = ParserState::Complete;
  return true;
}

// size is in hexa, format: SIZE\r\n
// Mozzila\r\n or 7\r\n
static bool parseChunkSize(ParserState& state, const std::string& buf, size_t& pos)
{
  if (pos >= buf.length())
  {
    Logger::Log(LogLevel::DEBUG, "Waiting for more data to read chunk size");
    return false;
  }

  size_t end = buf.find(HTTP_CRLF, pos);
  if (end == std::string::npos || !http_is_crlf_at(buf, end))
  {
    Logger::Log(LogLevel::ERROR, "Invalid chunk size format - missing CRLF");
    return false;
  }

  try
  {
    std::string line = buf.substr(pos, end - pos);
    size_t chunkSize = std::stoul(line, nullptr, 16);

    // Validate chunk size
    if (chunkSize > MAX_CHUNK_SIZE)
    {
      Logger::Log(LogLevel::ERROR, "Chunk size {} exceeds maximum allowed size of {}", chunkSize, MAX_CHUNK_SIZE);
      return false;
    }

    state.chunkSize = chunkSize;
    pos = end + 2;  // Skip CRLF
    state.state = (state.chunkSize == 0) ? ParserState::Complete : ParserState::ChunkData;
    return true;
  }
  catch (const std::exception& e)
  {
    Logger::Log(LogLevel::ERROR, "Failed to parse chunk size: {}", e.what());
    return false;
  }
  catch (...)
  {
    Logger::Log(LogLevel::ERROR, "Unknown error parsing chunk size");
    return false;
  }
}

// handle the actual chunk data in chunked transfer encoding
// read the specified number of bytes, expect \r\n after each chunk
static bool parseChunkData(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{
  // Check if chunkSize is valid
  if (state.chunkSize == 0)
  {
    Logger::Log(LogLevel::ERROR, "Invalid chunk size: 0");
    return false;
  }

  // Check for buffer overflow
  if (pos >= buf.size())
  {
    Logger::Log(LogLevel::DEBUG, "Waiting for more chunk data");
    return false;
  }

  // Calculate available space and needed bytes
  size_t available = buf.size() - pos;
  size_t needed = state.chunkSize + 2;  // +2 for CRLF

  if (available < needed)
  {
    Logger::Log(LogLevel::DEBUG, "Incomplete chunk data - waiting for more data");
    return false;
  }

  // Add chunk data to body
  req.body.append(buf, pos, state.chunkSize);
  pos += state.chunkSize;

  // Verify and skip CRLF
  if (!http_is_crlf_at(buf, pos))
  {
    Logger::Log(LogLevel::ERROR, "Missing CRLF after chunk data");
    return false;
  }
  pos += 2;  // Skip CRLF

  // Reset for next chunk
  state.state = ParserState::ChunkSize;
  return true;
}

bool parseHttpRequest(HTTPRequest& req, ParserState& state, const std::string& data)
{
  size_t pos = 0;

  while (pos < data.size() && state.state != ParserState::Complete)
  {
    switch (state.state)
    {
      case ParserState::StartLine:
        if (!parseRequestLine(req, state, data, pos))
        {
          Logger::Log(LogLevel::ERROR, "Failed to parse request line");
          state.state = ParserState::Error;
          return false;
        }
        state.state = ParserState::Headers;
        break;

      case ParserState::Headers:
        if (!parseHeaderLine(req, state, data, pos))
        {
          Logger::Log(LogLevel::ERROR, "Failed to parse headers");
          state.state = ParserState::Error;
          return false;
        }
        break;

      case ParserState::Body:
        if (!parseFixedBodyChunk(req, state, data, pos))
        {
          Logger::Log(LogLevel::DEBUG, "Incomplete body - waiting for more data");
          return false;
        }
        break;

      case ParserState::ChunkSize:
      case ParserState::ChunkData:
        if (!(state.state == ParserState::ChunkSize ? parseChunkSize(state, data, pos)
                                                    : parseChunkData(req, state, data, pos)))
        {
          Logger::Log(LogLevel::ERROR, "Failed to process chunked data");
          state.state = ParserState::Error;
          return false;
        }
        break;

      case ParserState::Error:
        Logger::Log(LogLevel::ERROR, "Parser error in data: {}...", data.substr(0, std::min(50UL, data.size())));
        return false;

      case ParserState::Complete:
        req.isComplete = true;
        return true;

      default:
        Logger::Log(LogLevel::ERROR, "Invalid parser state: {}", static_cast<int>(state.state));
        state.state = ParserState::Error;
        return false;
    }
  }
  return state.state == ParserState::Complete;
}

std::string serializeResponse(const HTTPResponse& res) {}
