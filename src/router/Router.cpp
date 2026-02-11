/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Router.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/29 13:35:29 by bewong            #+#    #+#             */
/*   Updated: 2026/01/29 13:35:29 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "router/Router.hpp"

#include <string_view>
#include <vector>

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

//   bool IsCgiRequest(const HTTPRequest& req)
//   {
//     std::string_view path = req.GetPath();  // normalized path
//     return MatchLocationPrefix(path, "/cgi-bin/");
//   }
}  // namespace

void Router::SetRoutes(std::vector<RouteView> routes, RouteView sererRoute)
{
  routes_ = std::move(routes);
  serverRoute_ = std::move(sererRoute);
}

HTTPResponse Router::Dispatch(const HTTPRequest& req)
{
  const RouteView& route = MatchRoute(req.GetPath());
  std::string_view path = req.GetPath();
  std::string_view remainder = path.substr(route.locationPrefix.size());

  if (remainder.empty())
    remainder = "/";

  HTTPResponse res;
  if (ShouldUseCgi(req, route))
    res = handler_.HandleCgi(req, route, remainder);
  else
    res = handler_.HandleMethods(req, route, remainder);
  return ApplyErrorPage(route, req, res);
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

bool Router::ShouldUseCgi(const HTTPRequest& /*req*/, const RouteView& route) const
{
  if (route.handler == RouteView::HandlerKind::Cgi)
    return true;
  return false;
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
