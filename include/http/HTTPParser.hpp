/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPParser.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:28:21 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/16 12:24:14 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPPARSER_HPP
#define HTTPPARSER_HPP

#include <cstddef>
#include <string>
#include <string_view>

#include "HTTPRequest.hpp"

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

    HTTPParser() = default;
    HTTPParser(const HTTPParser&) = default;
    HTTPParser& operator=(const HTTPParser&) = default;
    HTTPParser(HTTPParser&&) noexcept = default;
    HTTPParser& operator=(HTTPParser&&) noexcept = default;
    ~HTTPParser() = default;

    bool Parse(std::string_view data);
    bool IsComplete() const;
    bool HasError() const;

    const HTTPRequest& GetRequest() const;
    HTTPRequest TakeRequest();

    State GetState() const;
    void Reset();

  private:
    bool ParseStartLine();
    bool ParseHeaders();
    bool ParseBody();
    bool ParseChunked();

    HTTPRequest req_;
    State state_ = State::StartLine;
    std::string buffer_;
    std::size_t pos_ = 0;

    std::size_t content_length_ = 0;
    std::size_t body_read_ = 0;
    std::size_t chunk_size_ = 0;
};

#endif  // HTTPPARSER_HPP
