/* ************************************************************************** */
/*                                                                            */
/*                                                         ::::::::           */
/*   Validator.cpp                                       :+:    :+:           */
/*                                                      +:+                   */
/*   By: jstuhrin <jstuhrin@student.codam.nl>          +#+                    */
/*                                                    +#+                     */
/*   Created: 2026/02/12 10:14:00 by jstuhrin       #+#    #+#                */
/*   Updated: 2026/02/12 10:14:00 by jstuhrin       ########   odam.nl        */
/*                                                                            */
/* ************************************************************************** */

#ifndef BUILDER_HPP
#define BUILDER_HPP

#include <vector>
#include <cstdint>
#include <string>
#include <filesystem>
#include <optional>
#include <map>

#include "Lexer.hpp"
#include "Parser.hpp"

// struct cgi_configuration
// {
//     bool cgi_enabled = false;                                         // cgi off (on off), inheritance, block directive http and server
//     std::filesystem::path cgi_root = "./cgi-bin";                     // cgi_root ./cgi-bin (can be relative and absolute), inheritance, block directive http and server
//     std::unordered_map<std::string, std::filesystem::path> cgi_alias; // cgi_alias .ext /path/to/script (can be relative and absolute), inheritance, block directive http and server
// };

// std::filesytem::path GetRootOfResource(..., std::filesytem::path resource);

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
    unsigned allowedMask = M_GET;

    std::optional<ReturnRule> ret;
    std::map<std::uint16_t, std::string> errorPages;

    bool cgi = false;
    std::optional<std::map<std::string, std::filesystem::path>> cgiExePaths;
};

struct ServerView
{
  std::vector<std::string> hostNames;
  std::map<std::string, std::uint16_t> ipPortList;
  std::vector<RouteView> routes;
};

// struct routing
// {
//  ...
//  bool cgi_enabled; // defaults to false; if true then it takes precedent over cgi_extension and static serving
//  std::optional<std::filesystem::Path> cgi_extension; // if value is set then it takes precedent over static serving
// };

class Builder
{
  public:
    Builder(Parser& parser);
    Builder(const Builder& other) = delete;
    Builder(Builder&& other) = delete;
    Builder& operator=(const Builder& other) = delete;
    Builder& operator=(Builder&& other) = delete;
    ~Builder() = default;

    void Build();
    bool GetError() const;
    // CgiConfigs* GetCgiConfigs(std::string_view name, std::string_view locPref);
    RouteView* GetRouteView(std::string_view name, std::string_view locPref);
    ServerView* GetServerView(std::string_view targetName);

  private:
    void ExtractListen(Node& serverBlock, ServerView& serverView);
    void ExtractServer_name(Node& serverBlock, ServerView& serverView);
    void ExtractCgi(Node& httpBlock, RouteView& routeView);
    void ExtractCgi_extension(Node& httpBlock, RouteView& routeView);
    void ExtractIndex(Node& node, RouteView& routeView);
    void ExtractAutoindex(Node& node, RouteView& routeView);
    void ExtractClientMaxBodySize(Node& node, RouteView& routeView);
    void ExtractAllowed_methods(Node& node, RouteView& routeView);
    void ExtractReturn(Node& node, RouteView& routeView);
    void ExtractRoot(Node& node, RouteView& routeView);
    void ExtractAlias(Node& node, RouteView& routeView);
    void ExtractError_page(Node& node, RouteView& routeView);
    void ExtractLocationPrefix(Node& location, RouteView& routeView);
    void ExtractHttpData(ServerView& serverView, RouteView& routeView);
    void ExtractServerData(Node& http, ServerView& serverView, RouteView& routeView);
    void ExtractLocationData(Node& server, RouteView& routeView, std::size_t i);

    Parser& parser_;
    std::vector<ServerView> servers_;
    std::uint16_t defaultPort_;
};

#endif
