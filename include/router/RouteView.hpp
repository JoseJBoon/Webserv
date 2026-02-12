/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   RouteView.hpp                                      :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/10 09:51:31 by bewong        #+#    #+#                 */
/*   Updated: 2026/02/10 09:51:31 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef ROUTEVIEW_HPP
#define ROUTEVIEW_HPP

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>


struct RouteView
{
    enum MethodMask : unsigned
    {
      M_GET = 1u << 0,
      M_POST = 1u << 1,
      M_DELETE = 1u << 2
    };

    struct ReturnRule
    {
        std::uint16_t code;
        std::string target;
        std::string contentType = "text/plain; charset=utf-8";
    };

    std::string locationPrefix = "/";

    std::filesystem::path root = "./www";
    std::optional<std::filesystem::path> alias;
    std::string index = "index.html";

    bool autoindex = false;
    std::size_t clientMaxBody = 1u << 20;
    unsigned allowedMask = M_GET | M_POST | M_DELETE; // temporary until config parser is implemented

    std::optional<ReturnRule> ret;
    std::unordered_map<std::uint16_t, std::string> errorPages;
};

#endif  // ROUTEVIEW_HPP
