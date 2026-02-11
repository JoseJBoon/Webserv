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
#include <string_view>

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

class RequestHandler
{
  public:
    RequestHandler(void) = default;
    // RequestHandler(const RequestHandler& other) = default;
    RequestHandler& operator=(const RequestHandler& other) = default;
    RequestHandler(RequestHandler&& other) noexcept = default;
    RequestHandler& operator=(RequestHandler&& other) noexcept = default;
    ~RequestHandler(void) = default;

    HTTPResponse HandleMethods(const HTTPRequest& request, const RouteView& route, std::string_view remainder);
    HTTPResponse HandleCgi(const HTTPRequest& req, const RouteView& route, std::string_view remainder);

  private:
    HTTPResponse HandleGet(const HTTPRequest& req, const RouteView& route, std::string_view remainder);
    HTTPResponse HandlePost(const HTTPRequest& req, const RouteView& route, std::string_view remainder);
    HTTPResponse HandleDelete(const HTTPRequest& req, const RouteView& route, std::string_view remainder);

    std::optional<std::filesystem::path> ResolvePath(const RouteView& route, const std::string_view path, std::string_view remainder);
};

#endif
