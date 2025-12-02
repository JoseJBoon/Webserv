/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/02 11:34:57 by bewong            #+#    #+#             */
/*   Updated: 2025/12/02 11:34:57 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP

#include "HttpTypes.hpp"
#include <string>

struct HttpRequest
{
    std::string method;
    std::string uri;
    HttpVersion version;
    HttpHeaders headers;
    std::string body;

    HttpRequest();
    static HttpRequest parse(const std::string& request);
    std::string serialize() const;

    std::string get_header(std::string_view name) const;
    bool has_header(std::string_view name) const;
};

#endif
