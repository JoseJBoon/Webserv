/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPResponse.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/12 12:13:23 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/12 12:13:23 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <string>
#include <string_view>

#include "http/HTTPMessage.hpp"

class HTTPResponse : public HTTPMessage
{
  public:
    HTTPResponse(void) = default;
    HTTPResponse(const HTTPResponse&) = default;
    HTTPResponse& operator=(const HTTPResponse&) = default;
    HTTPResponse(HTTPResponse&&) noexcept = default;
    HTTPResponse& operator=(HTTPResponse&&) noexcept = default;
    ~HTTPResponse(void) override = default;

    static HTTPResponse MakeError(int code, std::string_view message);
    static HTTPResponse FromFile(std::string_view filepath);

    int GetStatusCode(void) const;
    const std::string& GetReason(void) const;

    void SetStatusCode(int code);
    void SetReason(const std::string& reason);
    void SetStatus(int code, const std::string& reason);

  private:
    int statusCode_ = 200;
    std::string reason_ = "OK";
};

#endif  // HTTPRESPONSE_HPP
