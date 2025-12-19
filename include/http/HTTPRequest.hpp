/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPRequest.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/12 12:12:54 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/19 11:20:55 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <string>
#include <string_view>

#include "http/HTTPMessage.hpp"
#include "http/HTTPTypes.hpp"

class HTTPRequest : public HTTPMessage
{
  public:
    HTTPRequest(void) = default;
    HTTPRequest(const HTTPRequest&) = default;
    HTTPRequest& operator=(const HTTPRequest&) = default;
    HTTPRequest(HTTPRequest&&) noexcept = default;
    HTTPRequest& operator=(HTTPRequest&&) noexcept = default;
    ~HTTPRequest(void) override = default;

    HTTP::Method GetMethod(void) const;
    std::string_view GetMethodString(void) const;

    std::string_view GetUri(void) const;
    std::string_view GetQuery(void) const;

    void SetMethod(HTTP::Method method);
    void SetTarget(std::string_view target);
    void SetMethod(std::string_view method);

    bool IsComplete(void) const;
    void SetComplete(bool complete);

	std::string NormalizePath(const std::string& path);

  private:
    HTTP::Method method_ = HTTP::Method::UNSUPPORTED;
    std::string target_; // "/path/file?x=1&y=2"
    std::string_view uri_; // "/path/file"
    std::string_view query_; // "x=1&y=2"
    bool isComplete_ = false;
};

#endif  // HTTPREQUEST_HPP
