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

#include <functional>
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

    void SetRoutes(std::vector<RouteView> routes, RouteView serverRoute);
    HTTPResponse Dispatch(const HTTPRequest& req);
    const RouteView& MatchRoute(std::string_view path) const;

#ifdef UNIT_TEST
    void SetRoutesForTest(std::vector<RouteView> routes, RouteView serverRoute)
    {
      routes_ = std::move(routes);
      serverRoute_ = std::move(serverRoute);
    }
#endif
#ifdef UNIT_TEST
  public:
    using DispatchHook = std::function<HTTPResponse(const HTTPRequest&, const RouteView&, std::string_view)>;
    void SetDispatchHookForTest(DispatchHook hook)
    {
      dispatchHook_ = std::move(hook);
    }
#endif

  private:
    HTTPResponse MakeReturnResponse(const RouteView::ReturnRule& rule);
    bool ShouldUseCgi(const HTTPRequest& req, const RouteView& /*route*/);
    HTTPResponse ApplyErrorPage(const RouteView& route, const HTTPRequest& req, HTTPResponse res);
    HTTPResponse DispatchHandler(const HTTPRequest& req, const RouteView& route, std::string_view remainder);

#ifdef UNIT_TEST
    DispatchHook dispatchHook_;
#endif

    std::vector<RouteView> routes_;
    RouteView serverRoute_;
    RequestHandler handler_;
};

#endif
