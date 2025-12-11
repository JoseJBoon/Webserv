/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPParser.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:28:21 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/11 15:36:11 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPPARSER_HPP
#define HTTPPARSER_HPP

#include <string>

#include "HTTPMessager.hpp"
#include "HTTPTypes.hpp"

struct HTTPRequest;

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

    HTTPParser(void);

    bool parse(std::string_view data);
    bool parseStartLine(void);
    bool parseHeaders(void);
    bool parseBody(void);
    bool parseChunked(void);
    bool isComplete(void) const;
    HTTPRequest takeRequest(void);

  private:
    HTTPRequest req_;
    State state_;
    std::string buffer_;
    size_t pos_;
};

#endif

