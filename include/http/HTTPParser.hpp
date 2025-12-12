/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPParser.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/02 15:28:21 by bewong            #+#    #+#             */
/*   Updated: 2025/12/12 16:55:49 by bewong           ###   ########.fr       */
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
    enum State
    {
      START_LINE,
      HEADERS,
      BODY,
      CHUNKED,
      DONE
    };

    HTTPParser(void) = default;
    HTTPParser(const HTTPParser&) = default;
    HTTPParser& operator=(const HTTPParser&) = default;
    HTTPParser(HTTPParser&& other) noexcept = default;
    HTTPParser& operator=(HTTPParser&& other) noexcept = default;
    ~HTTPParser(void) = default;

    bool Parse(const std::string& rawData);

    HTTPRequest GetRequest(void) const;
    HTTPResponse GetResponse(void) const;

    HTTPRequest TakeRequest(void);

  private:
    HTTPRequest req_;
    State state_ = START_LINE;
    std::string buffer_;
    size_t pos_ = 0;

    bool Parse(std::string_view);
    bool ParseStartLine(void);
    bool ParseHeaders(void);
    bool ParseBody(void);
    bool ParseChunked(void);
    bool IsComplete(void) const;
    void Reset(void);
};

#endif
