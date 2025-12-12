/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPRequest.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/12 12:12:54 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/12 12:12:54 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <string>

#include "HTTPMessage.hpp"

class HTTPRequest : public HTTPMessage
{
  public:
    HTTPRequest() = default;
    HTTPRequest(const HTTPRequest&) = default;
    HTTPRequest& operator=(const HTTPRequest&) = default;
    HTTPRequest(HTTPRequest&& other) noexcept = default;
    HTTPRequest& operator=(HTTPRequest&& other) noexcept = default;
    ~HTTPRequest() = default;

    const std::string& GetMethod(void) const;
    const std::string& GetUri(void) const;
    const std::string& GetQuery(void) const;
<<<<<<< HEAD

=======
    
>>>>>>> main
    void SetMethod(const std::string& method);
    void SetUri(const std::string& uri);
    void SetQuery(const std::string& query);

    bool IsComplete(void) const;
    void SetComplete(bool complete);

  private:
    HTTPMethod method_ = HTTPMethod::UNSUPPORT;
    std::string uri_;
    std::string query_;
    bool isComplete_ = false;
};

#endif
