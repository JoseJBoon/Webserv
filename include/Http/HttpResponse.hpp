/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/02 11:35:00 by bewong            #+#    #+#             */
/*   Updated: 2025/12/02 11:35:00 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_RESPONSE_HPP
#define HTTP_RESPONSE_HPP

#include "HttpTypes.hpp"
#include <string>

struct HttpResponse
{
    HttpVersion version;
    HttpHeaders headers;
    int status_code;
    std::string status_text;
    std::string body;

    HttpResponse(int code = 200, std::string_view text = "OK");
    
    HttpResponse& set_status(int code, std::string_view text = "");
    HttpResponse& set_header(std::string_view name, std::string_view value);
    HttpResponse& set_body(std::string_view body);
    std::string serialize() const;
};

#endif
