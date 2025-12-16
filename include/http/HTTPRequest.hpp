/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPRequest.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/12 12:12:54 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/16 19:23:02 by bewong        ########   odam.nl         */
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

    const std::string& GetUri(void) const;
    const std::string& GetQuery(void) const;

    void SetMethod(HTTPMethod method);
    void SetMethod(std::string_view method);
    void SetUri(const std::string& uri);
    void SetQuery(const std::string& query);

    bool IsComplete() const;
    void SetComplete(bool complete);


  private:
    HTTPMethod method_ = HTTPMethod::UNSUPPORTED;
    std::string uri_;
    std::string query_;
    bool isComplete_ = false;
};

#endif  // HTTPREQUEST_HPP
