/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   RequestHandler.hpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/26 17:02:58 by bewong            #+#    #+#             */
/*   Updated: 2026/01/26 17:02:58 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef REQUESTHANDLER_HPP
#define REQUESTHANDLER_HPP

#include <string>
#include <vector>
#include <cstddef>
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"

/*
    - method dispatch (GET/POST/DELETE)
    - static file serving
    - DELETE unlink
    - POST body acceptance
    - build correct HTTPResponse
*/

class RequestHandler
{
  public:
    struct RouteView
    {
        std::string root = "./www";
        std::string index = "index.html";
        bool autoindex = false;
        size_t clientMaxBody = 1 << 20;
    };

    RequestHandler(void) = default;
    RequestHandler(const RequestHandler& other) = default;
    RequestHandler& operator=(const RequestHandler& other) = default;
    RequestHandler(RequestHandler&& other) noexcept = default;
    RequestHandler& operator=(RequestHandler&& other) noexcept = default;
    ~RequestHandler(void) = default;

    RequestHandler(const RouteView& router);  // fake one
    HTTPResponse HandleMethods(const HTTPRequest& request);

  private:
    HTTPResponse HandleGet(const HTTPRequest& req);
    HTTPResponse HandlePost(const HTTPRequest& req);
    HTTPResponse HandleDelete(const HTTPRequest& req);
    HTTPResponse HandlePut(const HTTPRequest& req); // not sure we gonna handle this

    HTTPResponse MakeError(int status);
    HTTPResponse MethodNotAllowed(const std::vector<std::string>& allow);

    std::string resolvePath(const std::string& path);
    const RouteView& route_;
};

#endif
