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

#include <filesystem>
#include <optional>

#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "router/RouteView.hpp"

/*
    - method dispatch (GET/POST/DELETE)
    - static file serving
    - DELETE unlink
    - POST body acceptance
    - build correct HTTPResponse
*/

namespace fs = std::filesystem;

class RequestHandler
{
  public:
    RequestHandler(void) = default;
    RequestHandler(const RequestHandler& other) = default;
    RequestHandler& operator=(const RequestHandler& other) = default;
    RequestHandler(RequestHandler&& other) noexcept = default;
    RequestHandler& operator=(RequestHandler&& other) noexcept = default;
    ~RequestHandler(void) = default;

    explicit RequestHandler(RouteView router);  // fake one
    HTTPResponse HandleMethods(const HTTPRequest& request, const RouteView& route);
    HTTPResponse HandleCgi(const HTTPRequest& req, const RouteView& route);

  private:
    HTTPResponse HandleGet(const HTTPRequest& req, const RouteView& route);
    HTTPResponse HandlePost(const HTTPRequest& req, const RouteView& route);
    HTTPResponse HandleDelete(const HTTPRequest& req, const RouteView& route);

    std::optional<fs::path> ResolvePath(const RouteView& route, const std::string_view path);
};

#endif
