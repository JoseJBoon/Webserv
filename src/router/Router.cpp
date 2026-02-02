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

#include "router/RequestHandler.hpp"

namespace
{
  bool StartsWith(std::string_view s, std::string_view prefix)
  {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
  }

  bool IsCgiRequest(const HTTPRequest& req)
  {
    std::string_view path = req.GetPath();  // normalized path
    return StartsWith(path, "/cgi-bin/");
  }
}  // namespace

Router::Router(RequestHandler::RouteView route) : handler_(std::move(route)) {}

HTTPResponse Router::Dispatch(const HTTPRequest& req)
{
  if (IsCgiRequest(req))
    return handler_.HandleCgi(req);
  return handler_.HandleMethods(req);
}
