/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPResponse.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/14 10:48:28 by bewong        #+#    #+#                 */
/*   Updated: 2026/02/05 17:35:02 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <string>
#include <string_view>

#include "HTTPMessage.hpp"
#include "HTTPStatus.hpp"

class HTTPResponse : public HTTPMessage
{
  public:
    HTTPResponse(void) = default;
    HTTPResponse(const HTTPResponse& other) = default;
    HTTPResponse(HTTPResponse&& other) noexcept = default;
    HTTPResponse& operator=(const HTTPResponse& other) = default;
    HTTPResponse& operator=(HTTPResponse&& other) noexcept = default;
    ~HTTPResponse(void) = default;

    std::uint16_t GetStatusCode(void) const;
    const std::string& GetReason(void) const;
    const HTTP::Headers& Headers(void) const;

    void SetStatus(HTTP::Status status);

  private:
    HTTP::Status status_{HTTP::Status::OK};
    std::string reason_{"OK"};
};

#endif
