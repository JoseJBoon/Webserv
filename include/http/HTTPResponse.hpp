/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/12 11:46:09 by bewong            #+#    #+#             */
/*   Updated: 2025/12/12 11:46:09 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

class HTTPResponse : public HTTPMessage
{
  public:
    HTTPResponse() = default;
    HTTPResponse(const HTTPResponse&) = default;
    HTTPResponse& operator=(const HTTPResponse&) = default;
    HTTPResponse(HTTPResponse&& other) noexcept;
    HTTPResponse& operator=(HTTPResponse&& other) noexcept;
    ~HTTPResponse() = default;

    int GetStatusCode(void) const;
    const std::string& GetReason(void) const;
    
    void SetStatusCode(int code);
    void SetReason(const std::string& reason);
    void SetStatus(int code, const std::string& reason);

  private:
    int statusCode_ = 200;
    std::string reason_ = "OK";
};

#endif
