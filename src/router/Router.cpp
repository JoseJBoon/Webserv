/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Router.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/13 10:04:39 by bewong        #+#    #+#                 */
/*   Updated: 2026/02/13 10:04:39 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "router/Router.hpp"

#include <string_view>
#include <vector>

#include "http/ResponseFactory.hpp"
#include "router/RequestHandler.hpp"
#include "router/RouteView.hpp"

namespace
{
  bool MatchLocationPrefix(std::string_view path, std::string_view prefix)
  {
    if (prefix == "/")
      return true;
    if (path.size() < prefix.size() || path.compare(0, prefix.size(), prefix) != 0)
      return false;
    return (path.size() == prefix.size() || path[prefix.size()] == '/');
  }

  std::string_view ComputeRemainder(std::string_view path, std::string_view locationPref)
  {
    std::string_view rem = path.substr(locationPref.size());
    return rem.empty() ? std::string_view("/") : rem;
  }

  bool IsExternalURL(const std::string& s)
  {
    return s.rfind("http://", 0) == 0 || s.rfind("https://", 0) == 0;
  }

  std::optional<HTTPRequest> MakeInternalGet(std::string_view uri)
  {
    HTTPRequest req;

    req.SetMethod(HTTP::Method::GET);
    if (!req.SetTarget(uri))
      return std::nullopt;
    req.SetComplete(true);
    return req;
  }
}  // namespace

void Router::SetRoutes(std::vector<RouteView> routes, RouteView sererRoute)
{
  routes_ = std::move(routes);
  serverRoute_ = std::move(sererRoute);
}

const RouteView& Router::MatchRoute(std::string_view path) const
{
  const RouteView* best = &serverRoute_;
  std::size_t longestLen = best->locationPrefix.size();

  for (const RouteView& route : routes_)
  {
    if (!MatchLocationPrefix(path, route.locationPrefix))
      continue;
    if (route.locationPrefix.size() > longestLen)
    {
      best = &route;
      longestLen = route.locationPrefix.size();
    }
  }
  return *best;
}

HTTPResponse Router::DispatchHandler(const HTTPRequest& req, const RouteView& route, std::string_view remainder)
{
  if (ShouldUseCgi(req, route))
    return handler_.HandleCgi(req, route, remainder);
  return handler_.HandleMethods(req, route, remainder);
}

HTTPResponse Router::Dispatch(const HTTPRequest& req)
{
  const RouteView& route = MatchRoute(req.GetPath());

  if (route.ret)
    return MakeReturnResponse(*route.ret);

  const std::string_view remainder = ComputeRemainder(req.GetPath(), route.locationPrefix);

  HTTPResponse res = DispatchHandler(req, route, remainder);

  return ApplyErrorPage(route, req, std::move(res));
}

bool Router::ShouldUseCgi(const HTTPRequest& req, const RouteView& /*route*/) 
{
  return MatchLocationPrefix(req.GetPath(), "/cgi-bin");
}

HTTPResponse Router::DispatchWithRoute(const HTTPRequest& req, const RouteView& route)
{
  if (route.ret)
    return MakeReturnResponse(*route.ret);

  const std::string_view remainder = ComputeRemainder(req.GetPath(), route.locationPrefix);

  HTTPResponse res = DispatchHandler(req, route, remainder);
  return ApplyErrorPage(route, req, std::move(res));
}

// If there's no matching error_page mapping for this status code, return original response.
HTTPResponse Router::ApplyErrorPage(const RouteView& route, const HTTPRequest& req, HTTPResponse res)
{
  std::uint16_t code = static_cast<std::uint16_t>(res.GetStatusCode());

  if (code < 400)
    return res;

  auto it = route.errorPages.find(code);
  if (it == route.errorPages.end())
    return res;
  const std::string& target = it->second;

  // External redirect target
  if (IsExternalURL(target))
    return HTTP::response::MakeRedirect(static_cast<HTTP::Status>(code), target);

  // Build normalized internal GET request
  std::optional<HTTPRequest> internalOpt = MakeInternalGet(target);
  if (!internalOpt)
    return HTTP::response::MakeError(HTTP::Status::INTERNAL_SERVER_ERROR);

  HTTPRequest internal = std::move(*internalOpt);

  if (internal.GetPath() == req.GetPath())
    return res;

  const RouteView& secondRoute = MatchRoute(internal.GetPath());
  const std::string_view remainder = ComputeRemainder(internal.GetPath(), secondRoute.locationPrefix);
  return handler_.HandleMethods(internal, secondRoute, remainder);
}

HTTPResponse Router::MakeReturnResponse(const RouteView::ReturnRule& rule)
{
  if (rule.code >= 300 && rule.code < 400)
    return HTTP::response::MakeRedirect(static_cast<HTTP::Status>(rule.code), rule.target);
  return HTTP::response::MakeEmpty(static_cast<HTTP::Status>(rule.code));
}
// server
// {
//   root / var / www;

//   location / images
//   {
//     root / data / images;
//   }
// }

// 1. request : / images / logo.png
// -> the request starts with /images match with /images
// -> root = /data/images
// -> final path: /data/images/logo.png

// 2. request : /index.html
// -> .index.html doesnt start with /images
// -> no location match -> router falls back to root
// -> final path: /var/www/index.html

// 3. request : /foo/bar.txt
// -> no location match
// -> use server root
// -> final path: /var/www/foo/bar.txt
