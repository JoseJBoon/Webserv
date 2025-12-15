/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPParser.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:28:21 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/15 16:56:46 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPPARSER_HPP
#define HTTPPARSER_HPP

#include <string>
#include <string_view>

#include "HTTPMessage.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"
class HTTPParser
{
  public:
    enum class State
    {
      StartLine,
      Headers,
      Body,
      Chunked,
      Done,
      Error
    };

    HTTPParser(void) = default;
    HTTPParser(const HTTPParser&) = default;
    HTTPParser& operator=(const HTTPParser&) = default;
    HTTPParser(HTTPParser&& other) noexcept = default;
    HTTPParser& operator=(HTTPParser&& other) noexcept = default;
    ~HTTPParser(void) = default;

    bool Parse(std::string_view data);
    bool IsComplete(void) const;
    bool HasError(void) const;

    const HTTPRequest& GetRequest(void) const;
    HTTPRequest TakeRequest(void);

    State GetState(void) const;
    void Reset(void);

  private:
    bool ParseStartLine(void);
    bool ParseHeaders(void);
    bool ParseBody(void);
    bool ParseChunked(void);

    HTTPRequest req_;
    State state_ = State::StartLine;
    std::string buffer_;
    std::size_t pos_ = 0;
    size_t content_length_;
    size_t body_read_;
    size_t chunk_size_;
};

#endif
