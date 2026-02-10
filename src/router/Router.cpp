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

// namespace
// {
//   bool StartsWith(std::string_view s, std::string_view prefix)
//   {
//     return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
//   }

//   bool IsCgiRequest(const HTTPRequest& req)
//   {
//     std::string_view path = req.GetPath();  // normalized path
//     return StartsWith(path, "/cgi-bin/");
//   }
// }  // namespace

void Router::SetRoutes(std::vector<RouteView> routes, RouteView defaultRoute)
{
  routes_ = std::move(routes);
  defaultRoute_ = std::move(defaultRoute);
}

HTTPResponse Router::Dispatch(const HTTPRequest& req)
{
  const RouteView& route = MatchRoute(req.GetPath());

  if (ShouldUseCgi(req, route))
    return handler_.HandleCgi(req, route);

  return handler_.HandleMethods(req, route);
}

// const RouteView& Router::MatchRoute(std::string_view path) const {}

// bool Router::ShouldUseCgi(const HTTPRequest& req, const RouteView& route) const {}
