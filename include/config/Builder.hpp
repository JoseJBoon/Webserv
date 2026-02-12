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

// struct cgi_configuration
// {
//     bool cgi_enabled = false;                                         // cgi off (on off), inheritance, block directive http and server
//     std::filesystem::path cgi_root = "./cgi-bin";                     // cgi_root ./cgi-bin (can be relative and absolute), inheritance, block directive http and server
//     std::unordered_map<std::string, std::filesystem::path> cgi_alias; // cgi_alias .ext /path/to/script (can be relative and absolute), inheritance, block directive http and server
// };

std::filesytem::path GetRootOfResource(..., std::filesytem::path resource);

// struct RouteView
// {
//     enum MethodMask : unsigned
//     {
//       M_GET = 1u << 0,
//       M_POST = 1u << 1,
//       M_DELETE = 1u << 2
//     };

//     struct ReturnRule
//     {
//         std::uint16_t code;
//         std::string target;
//         std::string contentType = "text/plain; charset=utf-8";
//     };

//     std::string locationPrefix = "/";

//     std::filesystem::path root = "./www";
//     std::optional<std::filesystem::path> alias;
//     std::string index = "index.html";

//     bool autoindex = false;
//     std::size_t clientMaxBody = 1u << 20;
//     unsigned allowedMask = M_GET;

//     std::optional<ReturnRule> ret;
//     std::unordered_map<std::uint16_t, std::string> errorPages;
// };

class Builder
{
  public:
    Builder(Lexer& lexer, Parser& parser);
    Builder(const Builder& other) = delete;
    Builder(Builder&& other) = delete;
    Builder& Builder(const Builder& other) = delete;
    Builder& Builder(Builder&& other) = delete;
    ~Builder() = default;

    void Build();
    bool GetError() const;
    std::filesystem::path GetDocumentRoot(std::filesystem::path location);
    CgiConfigs& GetCgiConfigs();
    RouteView& GetRouteView();

  private:
    void PopulateDocumentRoots();
    void BuildRouteViews();
    void BuildCgiConfigs();
    Lexer& lexer_;
    Parser& parser_;
    bool error_;

    std::map<std::filesystem::path, std::filesystem::path> documentRoots_{};
};

#endif
