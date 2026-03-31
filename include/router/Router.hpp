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

// #include "NamespaceRequestHandler.hpp"
#include "config/RouteView.hpp"
// #include "config/ServerRegistry.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "config/ServerView.hpp"

class Router
{
  public:
    Router(void) = default;
    Router(const Router& other) = delete;
    Router(Router&& other) noexcept = default;
    Router& operator=(const Router& other) = delete;
    Router& operator=(Router&& other) noexcept = default;
    ~Router(void) = default;

    const RouteView* MatchRoute(const ServerView& server, std::string_view path) const;
    HTTPResponse Dispatch(const HTTPRequest& req, const ServerView& server, const RouteView& route) const;

  private:
    HTTPResponse MakeReturnResponse(const RouteView::ReturnRule& rule) const;
    bool ShouldUseCgi(const HTTPRequest& req, const RouteView& route) const;
    HTTPResponse ApplyErrorPage(const ServerView& server, const RouteView& route, const HTTPRequest& req,
                                HTTPResponse res) const;
    HTTPResponse DispatchHandler(const HTTPRequest& req, const RouteView& route, std::string_view remainder) const;

#ifdef UNIT_TEST
  public:
    void SetRoutesForTest(std::vector<RouteView> routes, RouteView serverRoute)
    {
      routes_ = std::move(routes);
      serverRoute_ = std::move(serverRoute);
    }

    using DispatchHook = std::function<HTTPResponse(const HTTPRequest&, const RouteView&, std::string_view)>;
    void SetDispatchHookForTest(DispatchHook hook)
    {
      dispatchHook_ = std::move(hook);
    }

  private:
    DispatchHook dispatchHook_;
#endif
};

#endif

