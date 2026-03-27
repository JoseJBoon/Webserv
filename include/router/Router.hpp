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

// #include <functional>
#include <string_view>
#include <vector>

#include "HTTPRouteView.hpp"
// #include "NamespaceRequestHandler.hpp"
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

    void SetRoutes(std::vector<HTTPRouteView> routes, HTTPRouteView serverRoute);
    HTTPResponse Dispatch(const HTTPRequest& req) const;
    const HTTPRouteView& MatchRoute(std::string_view path) const;

  private:
    HTTPResponse MakeReturnResponse(const HTTPRouteView::ReturnRule& rule) const;
    bool ShouldUseCgi(const HTTPRequest& req, const HTTPRouteView& /*route*/) const;
    HTTPResponse ApplyErrorPage(const HTTPRouteView& route, const HTTPRequest& req, HTTPResponse res) const;
    HTTPResponse DispatchHandler(const HTTPRequest& req, const HTTPRouteView& route, std::string_view remainder) const;

    std::vector<HTTPRouteView> routes_;
    HTTPRouteView serverRoute_;

#ifdef UNIT_TEST
  public:
    void SetRoutesForTest(std::vector<HTTPRouteView> routes, HTTPRouteView serverRoute)
    {
      routes_ = std::move(routes);
      serverRoute_ = std::move(serverRoute);
    }

    using DispatchHook = std::function<HTTPResponse(const HTTPRequest&, const HTTPRouteView&, std::string_view)>;
    void SetDispatchHookForTest(DispatchHook hook)
    {
      dispatchHook_ = std::move(hook);
    }

  private:
    DispatchHook dispatchHook_;

#endif
};

#endif
