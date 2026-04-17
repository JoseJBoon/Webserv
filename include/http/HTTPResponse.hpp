/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 10:48:28 by bewong            #+#    #+#             */
/*   Updated: 2026/04/17 15:06:30 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <cstdint>
#include <string>

#include "HTTPMessage.hpp"
#include "HTTPStatus.hpp"

class HTTPResponse : public HTTPMessage
{
  public:
    HTTPResponse() = default;
    HTTPResponse(const HTTPResponse& other) = default;
    HTTPResponse(HTTPResponse&& other) noexcept = default;
    HTTPResponse& operator=(const HTTPResponse& other) = default;
    HTTPResponse& operator=(HTTPResponse&& other) noexcept = default;
    ~HTTPResponse() override = default;

    std::uint16_t GetStatusCode() const;
    const std::string& GetReason() const;

    void SetStatus(HTTP::Status status);

  private:
    HTTP::Status status_{HTTP::Status::kOk};
    std::string reason_{"kOk"};
};

#endif
