/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPResponse.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/14 10:48:28 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/14 11:59:13 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <string_view>
#include <string>
#include <cstddef>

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

      size_t GetStatusCode(void) const;
      std::string_view GetReason(void) const;
      const HTTP::Headers& GetHeaders(void) const;

      void SetStatus(HTTP::Status status);

    private:
      HTTP::Status status_{HTTP::Status::OK};
      std::string reason_{"OK"};
};

#endif
