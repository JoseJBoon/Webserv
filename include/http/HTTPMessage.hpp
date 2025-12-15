/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPMessage.hpp                                   :+:    :+:            */
/*   HTTPMessager.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:29:51 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/02 15:29:51 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPMESSAGE_HPP
#define HTTPMESSAGE_HPP

#include <string>
#include <string_view>
#include <stdexcept>
#include "HTTPTypes.hpp"

class HTTPMessage
{
  public:
    HTTPMessage(void) = default;
    HTTPMessage(const HTTPMessage&) = default;
    HTTPMessage& operator=(const HTTPMessage&) = default;
    HTTPMessage(HTTPMessage&& other) noexcept = default;
    HTTPMessage& operator=(HTTPMessage&& other) noexcept = default;
    virtual ~HTTPMessage(void) = default;

	HTTPMessage(std::string ver, HTTPHeaders headers, std::string body);
    const std::string& GetVersion(void) const;
    const HTTPHeaders& GetHeaders(void) const;
    std::string GetHeader(const std::string& name) const;
    const std::string& GetBody(void) const;

    void SetVersion(const std::string& ver);
    void SetBody(const std::string& body);
    void SetHeader(const std::string& name, const std::string& value);

    void AddHeader(const std::string& name, const std::string& value);
    void RemoveHeader(const std::string& name);

    bool HasHeader(const std::string& name) const;

  private:
    std::string version_ = HTTP_VERSION;
    HTTPHeaders headers_;
    std::string body_;
};

#endif  // HTTPMESSAGE_HPP_
