/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/02 15:28:21 by bewong            #+#    #+#             */
/*   Updated: 2025/12/30 19:27:48 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPPARSER_HPP
#define HTTPPARSER_HPP

#include <cstddef>
#include <string>
#include <string_view>

#include "http/HTTPRequest.hpp"

class HTTPParser
{
  public:
    enum class ParserState
    {
      StartLine,
      Headers,
      Body,
      Chunked,
      Done,
      Error
    };

    enum class ParseResult
    {
        NeedMoreData,
        Done,
        Error
    };

    enum class ParseProgress //ParseProgress controls the parsing loop only.
    {
        NeedMoreData, // Stop parsing, wait for more bytes
        Advance // parse step is finished; control goes back to Parse() to decide what’s next.
    };

    struct ChunkState
    {
        enum class Phase
        {
          SizeLine,
          Data,
          DataCRLF,
          Trailer,
          Done
        };
        Phase phase = Phase::SizeLine;
        size_t remaining = 0;
    };

    HTTPParser(void) = default;
    HTTPParser(const HTTPParser&) = default;
    HTTPParser& operator=(const HTTPParser&) = default;
    HTTPParser(HTTPParser&&) noexcept = default;
    HTTPParser& operator=(HTTPParser&&) noexcept = default;
    ~HTTPParser(void) = default;

    ParseResult Parse(std::string_view data);
    bool IsComplete(void) const;
    bool HasError(void) const;

    const HTTPRequest& GetRequest(void) const;
    HTTPRequest TakeRequest(void);

    ParserState GetState(void) const;
    void Reset(void);

    static constexpr std::size_t kMaxRequestLine = 8000;

  private:
    ParseProgress ParseStartLine(void);
    ParseProgress ParseHeaders(void);
    ParseProgress ParseBody(void);
    ParseProgress ParseChunked(void);

    // for Parsing Chunk
    bool ParseChunkSize(void);
    bool ParseChunkData(void);
    bool ParseChunkCRLF(void);
    bool ParseChunkTrailer(void);

    bool ConsumeLine(const std::string& buf, size_t& pos, size_t& lineEnd);
    bool ParseRequestLine(const size_t lineStart, size_t lineEnd);
    bool ParseHeaderLine(const size_t lineStart, size_t lineEnd);
    void UpdateState(void);
    void Fail(void);

    HTTPRequest req_;
    ParserState state_ = ParserState::StartLine;
    std::string buffer_;
    std::size_t pos_ = 0;

    std::size_t contentLength_ = 0;
    std::size_t bodyRead_ = 0;
    ChunkState chunk_;
};

#endif  // HTTPPARSER_HPP
