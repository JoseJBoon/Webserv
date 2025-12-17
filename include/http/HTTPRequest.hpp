/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPRequest.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/12 12:12:54 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/17 18:22:06 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <string>
#include <string_view>

#include "HTTPMessage.hpp"

class HTTPRequest : public HTTPMessage
{
  public:
    HTTPRequest(void) = default;
    HTTPRequest(const HTTPRequest&) = default;
    HTTPRequest& operator=(const HTTPRequest&) = default;
    HTTPRequest(HTTPRequest&&) noexcept = default;
    HTTPRequest& operator=(HTTPRequest&&) noexcept = default;
    ~HTTPRequest(void) override = default;

    HTTPMethod GetMethod(void) const;
    std::string_view GetMethodString(void) const;

    std::string_view GetUri(void) const;
    std::string_view GetQuery(void) const;

    void SetMethod(HTTPMethod method);
    void SetTarget(std::string_view target);
    void SetMethod(std::string_view method);
    void SetUri(std::string_view uri);
    void SetQuery(std::string_view query);

    bool IsComplete() const;
    void SetComplete(bool complete);


  private:
    HTTPMethod method_ = HTTPMethod::UNSUPPORTED;
    std::string_view target_;
    std::string_view uri_;
    std::string_view query_;
    bool isComplete_ = false;
};

#endif  // HTTPREQUEST_HPP
