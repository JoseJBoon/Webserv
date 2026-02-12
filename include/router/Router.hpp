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

#include <string_view>
#include <vector>

#include "RequestHandler.hpp"
#include "RouteView.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"

class Router
{
  public:
    Router(void) = default;
    Router(const Router& other) = delete;
    Router(Router&& other) noexcept = delete;
    Router& operator=(const Router& other) = delete;
    Router& operator=(Router&& other) noexcept = delete;
    ~Router(void) = default;

    void SetRoutes(std::vector<RouteView> routes, RouteView sererRoute);
    HTTPResponse Dispatch(const HTTPRequest& req);

#ifdef UNIT_TEST
    void SetRoutesForTest(std::vector<RouteView> routes, RouteView serverRoute)
    {
      routes_ = std::move(routes);
      serverRoute_ = std::move(serverRoute);
    }
#endif

  private:
    const RouteView& MatchRoute(std::string_view path) const;
    bool ShouldUseCgi(const HTTPRequest& req, const RouteView& /*route*/) const;
    HTTPResponse ApplyErrorPage(const RouteView& route, const HTTPRequest& req, HTTPResponse res);
    HTTPResponse MakeReturnResponse(const RouteView::ReturnRule& rule);
    HTTPResponse DispatchHandler(const HTTPRequest& req, const RouteView& route, std::string_view remainder);

    std::vector<RouteView> routes_;
    RouteView serverRoute_;
    RequestHandler handler_;
};

#endif
