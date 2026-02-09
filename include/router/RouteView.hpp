/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   RouteView.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/09 10:32:17 by bewong            #+#    #+#             */
/*   Updated: 2026/02/09 10:32:17 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef ROUTEVIEW_HPP
#define ROUTEVIEW_HPP

#include <string>
#include <optional>
#include <filesystem>

namespace fs = std::filesystem;

struct RouteView
{
    enum MethodMask : unsigned
    {
      M_GET = 1 << 0,
      M_POST = 1 << 1,
      M_DELETE = 1 << 2
    };

    enum class RouteKindHandler
    {
      Static,
      Cgi
    };

    std::string locationPrefix = "/";
    fs::path root = "./www";
    std::optional<fs::path> alias;
    std::string index = "index.html";
    bool autoindex = false;
    size_t clientMaxBody = 1 << 20;
    unsigned allowedMask = M_GET;

    RouteKindHandler kind_ = RouteKindHandler::Static;
};

#endif
