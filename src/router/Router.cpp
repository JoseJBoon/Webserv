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

Router::Router(const RequestHandler::RouteView& route) : handler_(std::move(route)) {}

HTTPResponse Router::Dispatch(const HTTPRequest& req)
{
  return handler_.HandleMethods(req);
}
