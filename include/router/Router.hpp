/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Router.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/29 13:10:28 by bewong        #+#    #+#                 */
/*   Updated: 2026/01/29 13:10:28 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef ROUTER_HPP
#define ROUTER_HPP


#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "RequestHandler.hpp"

class Router
{
  public:
    Router(void) = delete;
    Router(const Router& other) = delete;
    Router(Router&& other) noexcept = delete;
    Router& operator=(const Router& other) = delete;
    Router& operator=(Router&& other) noexcept = delete;
    ~Router(void) = default;

    explicit Router(const RequestHandler::RouteView& route);
    HTTPResponse Dispatch(const HTTPRequest& req);

  private:
    RequestHandler handler_;
};

#endif
