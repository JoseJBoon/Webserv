/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   RequestHandler.hpp                                 :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/29 13:10:28 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/29 13:10:28 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef REQUESTHANDLER_HPP
#define REQUESTHANDLER_HPP

#include <cstddef>
#include <string>
#include <vector>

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

    explicit RequestHandler(RouteView router);  // fake one
    HTTPResponse HandleMethods(const HTTPRequest& request);
    HTTPResponse HandleCgi(const HTTPRequest& req);

  private:
    HTTPResponse HandleGet(const HTTPRequest& req);
    HTTPResponse HandlePost(const HTTPRequest& req);
    HTTPResponse HandleDelete(const HTTPRequest& req);

    HTTPResponse MethodNotAllowed(const std::vector<std::string>& allow);

    std::string ResolvePath(const std::string_view path);
    RouteView route_;
};

#endif
