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

#include "config/RouteView.hpp"
#include "http/ResponseFactory.hpp"
#include "router/NamespaceRequestHandler.hpp"

namespace Response = HTTP::response;
using Status = HTTP::Status;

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

    req.SetMethod(HTTP::Method::kGet);
    if (!req.SetTarget(uri))
      return std::nullopt;
    req.SetComplete(true);
    return req;
  }
}  // namespace

const RouteView* Router::MatchRoute(const ServerView& server, std::string_view path) const
{
  const RouteView* best = nullptr;
  std::size_t bestLen = 0;

  for (const RouteView& route : server.routes)
  {
    if (!MatchLocationPrefix(path, route.locationPrefix))
      continue;

    if (route.locationPrefix.size() >= bestLen)
    {
      best = &route;
      bestLen = route.locationPrefix.size();
    }
  }
  return best;
}

HTTPResponse DispatchHandler(const HTTPRequest& req, const RouteView& route, std::string_view remainder) const;
{
#ifdef UNIT_TEST
  if (dispatchHook_)
    return dispatchHook_(req, route, remainder);
#endif
  if (ShouldUseCgi(req, route))
    return RequestHandler::HandleCgi(req, route, remainder);
  return RequestHandler::HandleMethods(req, route, remainder);
}

HTTPResponse Router::Dispatch(const HTTPRequest& req, const ServerView& server, const RouteView& route) const
{
  if (route.returnDirective.has_value())
    return MakeReturnResponse(*route.returnDirective);

  std::string_view remainder = ComputeRemainder(req.GetPath(), route.locationPrefix);

  HTTPResponse res = DispatchHandler(req, route, remainder);
  return ApplyErrorPage(server, route, req, std::move(res));
}

bool Router::ShouldUseCgi(const HTTPRequest& req, const RouteView& /*route*/) const
{
  return MatchLocationPrefix(req.GetPath(), "/cgi-bin");
}

// If there's no matching error_page mapping for this status code, return original response.
HTTPResponse Router::ApplyErrorPage(const ServerView& server, const RouteView& route, const HTTPRequest& req,
                                    HTTPResponse res) const
{
  const std::uint16_t origCode = static_cast<std::uint16_t>(res.GetStatusCode());
  if (origCode < 400)
    return res;

  auto it = route.errorPages.find(origCode);
  if (it == route.errorPages.end())
  {
    it = serverRoute.errorPages.find(origCode);
    if (it == serverRoute.errorPages.end())
      return res;
  }

  const std::string& target = it->second;

  if (IsExternalURL(target))
    return Response::MakeRedirect(Status::kFound, target);

  // Build normalized internal GET request
  std::optional<HTTPRequest> internalOpt = MakeInternalGet(target);
  if (!internalOpt)
    return Response::MakeError(Status::kInternalServerError);

  HTTPRequest internal = std::move(*internalOpt);
  if (internal.GetPath() == req.GetPath())
    return res;

  const RouteView& secondRoute = MatchRoute(internal.GetPath());
  const std::string_view remainder = ComputeRemainder(internal.GetPath(), secondRoute.locationPrefix);

  HTTPResponse page = DispatchHandler(internal, secondRoute, remainder);

  // If the error page itself fails, keep original error response
  if (static_cast<std::uint16_t>(page.GetStatusCode()) >= 400)
    return res;
  page.SetStatus(static_cast<Status>(res.GetStatusCode()));
  return page;
}

HTTPResponse Router::MakeReturnResponse(const RouteView::ReturnRule& rule) const
{
  const auto st = static_cast<Status>(rule.code);

  if (rule.code >= 300 && rule.code < 400)
  {
    if (rule.target.empty())
      return Response::MakeError(Status::kInternalServerError);
    return Response::MakeRedirect(st, rule.target);
  }

  if (rule.code >= 400)
    return Response::MakeError(st);
  // For 2xx/other non-error codes, empty is fine
  return Response::MakeEmpty(st);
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
