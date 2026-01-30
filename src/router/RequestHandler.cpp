/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   RequestHandler.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/29 14:42:48 by bewong            #+#    #+#             */
/*   Updated: 2026/01/29 14:42:48 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "router/RequestHandler.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

#include "http/ResponseFactory.hpp"

namespace fs = std::filesystem;

RequestHandler::RequestHandler(RouteView router) : route_(std::move(router)) {}

/*************************************************** Helpers **********************************************************/
namespace
{
  struct PathInfo
  {
      bool exists = false;
      bool isDir = false;
      bool isFile = false;
  };

  bool ReadFile(const fs::path& path, std::string& out)
  {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs)
      return false;
    ifs.seekg(0, std::ios::end);
    if (!ifs)
      return false;
    std::streamsize size = ifs.tellg();
    if (size < 0)
      return false;
    ifs.seekg(0, std::ios::beg);
    if (!ifs)
      return false;

    out.clear();
    out.resize(static_cast<std::size_t>(size));
    if (size == 0)
      return true;
    ifs.read(&out[0], size);
    return static_cast<bool>(ifs);
  }

  //   bool WriteFile(const fs::path& path, std::string_view data)
  //   {
  //     std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
  //     if (!ofs)
  //       return false;
  //     ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
  //     return ofs.good();
  //   }

  PathInfo InspectPath(const fs::path& path)
  {
    std::error_code ec;
    PathInfo info;

    info.exists = fs::exists(path, ec);
    if (ec || !info.exists)
      return info;
    info.isDir = fs::is_directory(path, ec);
    info.isFile = fs::is_regular_file(path, ec);
    return info;
  }

  std::string JoinAllow(const std::vector<std::string>& allow)
  {
    std::string out;
    for (std::size_t i = 0; i < allow.size(); ++i)
    {
      if (i)
        out += ", ";
      out += allow[i];
    }
    return out;
  }

  // Directory request -> check index; index missing + autoindex enabled -> listing; index missing + autoindex disabled
  // -> 403
  std::optional<HTTPResponse> TryServeIndex(const RequestHandler::RouteView& route, const fs::path& dirFsPath)
  {
    fs::path idx = dirFsPath / route.index;
    PathInfo idxInfo = InspectPath(idx);

    if (!idxInfo.exists || !idxInfo.isFile)
      return std::nullopt;
    std::string body;
    if (!ReadFile(idx, body))
      return HTTP::response::MakeError(HTTP::Status::INTERNAL_SERVER_ERROR);
    return HTTP::response::MakeFile(HTTP::Status::OK, idx.string(), std::move(body));
  }

  // iterate over directory and make a listing
  HTTPResponse MakeAutoIndex(const RequestHandler::RouteView& route, const fs::path& dirFsPath,
                             std::string_view urlPath)
  {
    if (!route.autoindex)
      return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);
    std::error_code ec;
    std::ostringstream html;

    html << "<!doctype html><html><head><meta charset='utf-8'>"
         << "<title>Index of " << urlPath << "</title></head><body>"
         << "<h1>Index of " << urlPath << "</h1><ul>";
    if (urlPath != "/")
      html << "<li><a href='../'>../</a></li>";
    // passing ec to directory_iterator and is_directory to avoid exception
    for (fs::directory_iterator it(dirFsPath, ec); !ec && it != fs::directory_iterator(); ++it)
    {
      const std::string name = it->path().filename().string();
      bool isDir = it->is_directory(ec);
      if (ec)
      {
        ec.clear();
        isDir = false;
      }
      std::string href(urlPath);
      if (!href.empty() && href.back() != '/')
        href.push_back('/');
      href += name;
      if (isDir)
        href.push_back('/');
      html << "<li><a href='" << href << "'>" << name << (isDir ? "/" : "") << "</a></li>";
    }
    html << "</ul></body></html>";
    return HTTP::response::MakeHTML(HTTP::Status::OK, html.str());
  }

  HTTPResponse HandleDirectoryGet(const RequestHandler::RouteView& route, const fs::path& dirFsPath,
                                  std::string_view urlPath)
  {
    if (std::optional<HTTPResponse> idx = TryServeIndex(route, dirFsPath))
      return std::move(*idx);

    return MakeAutoIndex(route, dirFsPath, urlPath);
  }
}  // namespace
/************************************************** Dispatch **********************************************************/

HTTPResponse RequestHandler::HandleMethods(const HTTPRequest& request)
{
  const std::string_view method = request.GetMethodString();
  if (method == "GET")
    return HandleGet(request);
  if (method == "POST")
    return HandlePost(request);
  if (method == "DELETE")
    return HandleDelete(request);
  return MethodNotAllowed({"GET", "POST", "DELETE"});
}

/********************************************** Response helpers ******************************************************/

/*
    HTTP/1.1 405 Method Not Allowed
    Allow: GET, HEAD, OPTIONS
    Content-Type: text/plain; charset=utf-8
    Content-Length: 23

    Method Not Allowed
*/
HTTPResponse RequestHandler::MethodNotAllowed(const std::vector<std::string>& allow)
{
  HTTPResponse res = HTTP::response::MakeText(HTTP::Status::METHOD_NOT_ALLOWED, "Method Not Allowed\n");

  if (!allow.empty())  // allow can be empty
    res.SetHeader("Allow", JoinAllow(allow));
  return res;
}

/************************************************ Path helper *********************************************************/

/*
    map a URL path to a filesystem path, enforce a boundary so the request can’t escape the configured root
    The result is inside route_.root
    1. client req: GET /images/logo.png
    2. route_.root = "/srv/www"
    3. result (1+2): /srv/www/images/logo.png
*/
std::string RequestHandler::ResolvePath(const std::string_view path)
{
  std::string realPath(path);
  while (!realPath.empty() && realPath[0] == '/')
    realPath.erase(0, 1);  // make it relative
  fs::path root = fs::absolute(route_.root).lexically_normal();
  fs::path joined = (root / realPath).lexically_normal();

  const std::string rootStr = root.string();
  const std::string joinedStr = joined.string();

  // prefix check: joined must be inside root
  if (joinedStr.size() < rootStr.size() || joinedStr.compare(0, rootStr.size(), rootStr) != 0)
    return {};
  // If root is "/x/y" and joined is "/x/yzzz" that prefix check is wrong — guard it:
  if (joinedStr.size() > rootStr.size())
  {
    const char sep = fs::path::preferred_separator;
    if (rootStr.back() != sep && joinedStr[rootStr.size()] != sep)
      return {};
  }
  return joinedStr;
}

// // ------------------------------- GET ----------------------------------------

HTTPResponse RequestHandler::HandleGet(const HTTPRequest& req)
{
  HTTPResponse res;
  const std::string_view urlPath = req.GetPath();
  const std::string resolved = ResolvePath(urlPath);
  if (resolved.empty())
    return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);
  fs::path p(resolved);
  PathInfo info = InspectPath(p);
  if (!info.exists)
    return HTTP::response::MakeError(HTTP::Status::NOT_FOUND);
  // ---- directory ----
  if (info.isDir)
  {
    if (!urlPath.empty() && urlPath.back() != '/')
      return HTTP::response::MakeRedirect(HTTP::Status::MOVED_PERMANENTLY, std::string(urlPath) + "/");

    return HandleDirectoryGet(route_, p, urlPath);
  }

  // ---- file ----
  if (!info.isFile)
    return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);

  std::string body;
  if (!ReadFile(p, body))
    return HTTP::response::MakeError(HTTP::Status::INTERNAL_SERVER_ERROR);

  return HTTP::response::MakeFile(HTTP::Status::OK, p.string(), std::move(body));
}

HTTPResponse RequestHandler::HandlePost(const HTTPRequest& req)
{
  (void)req;
  return HTTP::response::MakeEmpty(HTTP::Status::NOT_IMPLEMENTED);
}
HTTPResponse RequestHandler::HandleDelete(const HTTPRequest& req)
{
  (void)req;
  return HTTP::response::MakeEmpty(HTTP::Status::NOT_IMPLEMENTED);
}
