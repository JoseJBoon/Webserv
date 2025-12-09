/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/09 17:14:02 by bewong            #+#    #+#             */
/*   Updated: 2025/12/09 19:58:24 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HTTPParser.hpp"
#include "Logger.hpp"

#include <sstream>
#include <algorithm>

static std::string trim(const std::string& str)
{
  constexpr char* whitespace = " \t\v\r\n";
  std::size_t start = str.find_first_not_of(whitespace);
  if (start == std::string::npos)
    return "";
  std::size_t end = str.find_last_not_of(whitespace);
  return (start == end ? std::string() : str.substr(start, end - start + 1));
}

// METHOD REQUEST_URI HTTP/VERSION\r\n 
// GET /index.html HTTP/1.1
static bool parseRequestLine(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{

}

//Header-Name: value\r\n
//Host: example.com
// Content-Type: text/html
// Content-Length: 42
static bool parserHeaderLine(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{
  
}

// read exactly Content-Length bytes non chunked HTTP request
static bool parseFixedBodyChunk(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{
  size_t remaining = buf.size() - pos;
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
    return false;
  // Find the end of the current line
  size_t end = buf.find("\r\n", pos);
  if (end == std::string::npos)
    return false;
  // Extract the hex string
   try
   {
        std::string line = buf.substr(pos, end - pos);
        state.chunkSize = std::stoul(line, nullptr, 16);
        pos = end + 2;  // Skip \r\n
        state.state = (state.chunkSize == 0) ? ParserState::Complete : ParserState::ChunkData;
        return true;
    }
    catch (...)
    {
        return false;  // Handle stoul conversion errors
    }
}

// handle the actual chunk data in chunked transfer encoding
// read the specified number of bytes, expect \r\n after each chunk
static bool parseChunkData(HTTPRequest& req, ParserState& state, const std::string& buf, size_t& pos)
{
  // Check if there's enough data in the buffer, need at least (chunk size + 2) bytes (for \r\n)
  if (buf.size() - pos < state.ChunkSize + 2)
    return false;
  // add the chunk data to the body
  req.body.append(buf, pos, state.ChunkSize);
  // move pos past the chunk data and trailing \r\n
  pos += state.ChunkSize + 2;
  // switch back to ChunkSize state to read next chunk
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
          return false;
        break;
      case ParserState::Headers:
        if (!parseHeaderLine(req, state, data, pos))
          return false;
        break;
      case ParserState::Body:
        if (!parseFixedBodyChunk(req, state, data, pos))
          return false;
        break;
      case ParserState::ChunkSize:
        if (!parseChunkSize(state, data, pos))
          return false;
        break;
      case ParserState::ChunkData:
        if (!parseChunkData(req, state, data, pos))
          return (false);
        break;
      case ParserState::Error:
        Logger::Log(LogLevel::ERROR, "Parser error in data: {}", data);
        return false;
      case ParserState::Complete:
        req.isComplete = true;
        return true;
      default:
        return false;
    }
  }
  return state.state == ParserState::Complete;
}

std::string serializeResponse(const HTTPResponse& res)
{
  
}
