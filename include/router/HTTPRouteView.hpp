/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPRouteView.hpp                                      :+:    :+:            */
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

struct HTTPRouteView
{
    enum class MethodMask : unsigned
    {
      kNone = 0,
      kGet = 1u << 0,
      kPost = 1u << 1,
      kDelete = 1u << 2,
      kAll = kGet | kPost | kDelete,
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
    MethodMask allowedMask = MethodMask::kAll;

    std::optional<ReturnRule> ret;
    std::unordered_map<std::uint16_t, std::string> errorPages;
};

constexpr HTTPRouteView::MethodMask operator|(HTTPRouteView::MethodMask a, HTTPRouteView::MethodMask b)
{
  return static_cast<HTTPRouteView::MethodMask>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}

constexpr bool Has(HTTPRouteView::MethodMask set, HTTPRouteView::MethodMask bit)
{
  return (static_cast<unsigned>(set) & static_cast<unsigned>(bit)) != 0;
}

#endif  // ROUTEVIEW_HPP
