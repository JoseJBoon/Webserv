/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   RequestHandler.cpp                                 :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/13 10:05:04 by bewong        #+#    #+#                 */
/*   Updated: 2026/02/13 10:05:04 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "router/RequestHandler.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>

#include "http/ResponseFactory.hpp"
#include "router/RouteView.hpp"

namespace fs = std::filesystem;
using Status = HTTP::Status;


/*************************************************** Helpers **********************************************************/
namespace
{

  enum class FsResult
  {
    Ok,
    PermissionDenied,
    IOError
  };

  struct PathInfo
  {
      bool exists = false;
      bool isDir = false;
      bool isFile = false;
  };

  bool HasAnyPerm(const fs::file_status& st, fs::perms owner, fs::perms group, fs::perms others)
  {
    const fs::perms p = st.permissions();
    return ((p & owner) != fs::perms::none) || ((p & group) != fs::perms::none) || ((p & others) != fs::perms::none);
  }

  bool HasWriteExecPerm(const fs::file_status& st)
  {
    const fs::perms p = st.permissions();

    return (((p & fs::perms::owner_write) != fs::perms::none) && ((p & fs::perms::owner_exec) != fs::perms::none)) ||
           (((p & fs::perms::group_write) != fs::perms::none) && ((p & fs::perms::group_exec) != fs::perms::none)) ||
           (((p & fs::perms::others_write) != fs::perms::none) && ((p & fs::perms::others_exec) != fs::perms::none));
  }

  unsigned MethodToMask(std::string_view m)
  {
    if (m == "GET")
      return RouteView::M_GET;
    if (m == "POST")
      return RouteView::M_POST;
    if (m == "DELETE")
      return RouteView::M_DELETE;
    return 0;  // unsupported by server
  }

  FsResult ReadFile(const fs::path& path, std::string& out)
  {
    out.clear();
    std::error_code ec;
    fs::file_status st = fs::status(path, ec);
    if (ec)
      return FsResult::IOError;

    if (!HasAnyPerm(st, fs::perms::owner_read, fs::perms::group_read, fs::perms::others_read))
      return FsResult::PermissionDenied;

    std::ifstream ifs(path, std::ios::binary);
    if (!ifs)
      return FsResult::IOError;

    ifs.seekg(0, std::ios::end);
    if (!ifs)
      return FsResult::IOError;

    std::streamsize size = ifs.tellg();
    if (size < 0)
      return FsResult::IOError;

    ifs.seekg(0, std::ios::beg);
    if (!ifs)
      return FsResult::IOError;

    out.resize(static_cast<std::size_t>(size));
    if (size > 0 && !ifs.read(&out[0], size))
      return FsResult::IOError;

    return FsResult::Ok;
  }

  FsResult WriteFile(const fs::path& path, std::string_view data)
  {
    std::error_code ec;

    fs::path parent = path.parent_path();
    if (!parent.empty())
    {
      auto st = fs::status(parent, ec);
      if (ec)
        return FsResult::IOError;
      if (!HasAnyPerm(st, fs::perms::owner_write, fs::perms::group_write, fs::perms::others_write))
        return FsResult::PermissionDenied;
    }

    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs)
      return FsResult::IOError;

    ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
    if (!ofs)
      return FsResult::IOError;

    return FsResult::Ok;
  }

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

  std::string BuildAllowHeader(unsigned mask)
  {
    std::string out;
    auto add = [&](const char* s)
    {
      if (!out.empty())
        out += ", ";
      out += s;
    };

    if (mask & RouteView::M_GET)
      add("GET");
    if (mask & RouteView::M_POST)
      add("POST");
    if (mask & RouteView::M_DELETE)
      add("DELETE");

    return out;
  }

  // Directory request -> check index; index missing + autoindex enabled -> listing; index missing + autoindex disabled
  // -> 403
  std::optional<HTTPResponse> TryServeIndex(const RouteView& route, const fs::path& dirFsPath)
  {
    fs::path idx = dirFsPath / route.index;
    PathInfo idxInfo = InspectPath(idx);

    if (!idxInfo.exists || !idxInfo.isFile)
      return std::nullopt;

    std::string body;
    switch (ReadFile(idx, body))
    {
      case FsResult::Ok:
        return HTTP::response::MakeFile(Status::OK, idx.string(), std::move(body));
      case FsResult::PermissionDenied:
        return HTTP::response::MakeError(Status::FORBIDDEN);
      default:
        return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);
    }
  }

  // iterate over directory and make a listing
  HTTPResponse MakeAutoIndex(const RouteView& route, const fs::path& dirFsPath, std::string_view urlPath)
  {
    if (!route.autoindex)
      return HTTP::response::MakeError(Status::FORBIDDEN);
    std::error_code ec;
    std::ostringstream html;

    html << "<!doctype html><html><head><meta charset='utf-8'>"
         << "<title>Index of " << urlPath << "</title></head><body>"
         << "<h1>Index of " << urlPath << "</h1><ul>";
    if (urlPath != "/")
      html << "<li><a href='../'>../</a></li>";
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
    return HTTP::response::MakeHTML(Status::OK, html.str());
  }

  HTTPResponse HandleDirectoryGet(const RouteView& route, const fs::path& dirFsPath, std::string_view urlPath)
  {
    if (std::optional<HTTPResponse> idx = TryServeIndex(route, dirFsPath))
      return std::move(*idx);

    return MakeAutoIndex(route, dirFsPath, urlPath);
  }
}  // namespace
/************************************************** Dispatch **********************************************************/

HTTPResponse RequestHandler::HandleMethods(const HTTPRequest& request, const RouteView& route,
                                           std::string_view remainder)
{
  const unsigned method = MethodToMask(request.GetMethodString());

  if (method == 0)
    return HTTP::response::MakeError(Status::NOT_IMPLEMENTED);
  if ((route.allowedMask & method) == 0)
  {
    HTTPResponse res = HTTP::response::MakeError(Status::METHOD_NOT_ALLOWED);
    res.SetHeader("Allow", BuildAllowHeader(route.allowedMask));
    return res;
  }

  const std::string_view urlPath = request.GetPath();
  if ((method == RouteView::M_POST || method == RouteView::M_DELETE) &&
      urlPath.size() > 1 && urlPath.back() == '/')
    return HTTP::response::MakeError(Status::BAD_REQUEST);
  if (method == RouteView::M_GET)
    return HandleGet(request, route, remainder);
  if (method == RouteView::M_POST)
    return HandlePost(request, route, remainder);
  if (method == RouteView::M_DELETE)
    return HandleDelete(request, route, remainder);

  return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);
}

/************************************************ Path helper *********************************************************/

/*
    map a URL path to a filesystem path, enforce a boundary so the request can’t escape the configured root
    The result is inside route_.root
    1. client req: GET /images/logo.png
    2. route_.root = "/srv/www"
    3. result (1+2): /srv/www/images/logo.png

    The join result is normalized and then checked to ensure it stays inside the chosen base
    directory (root/alias). If the request would escape the base (e.g. via ".."), the function
    returns std::nullopt (caller should treat as 403).
  - weakly_canonical protects against symlink escapes by resolving the existing parts of the path before the boundary
  check.
*/

std::optional<fs::path> RequestHandler::ResolvePath(const RouteView& route, std::string_view path,
                                                    std::string_view remainder)
{
  std::string_view tail = route.alias ? remainder : path;
  while (!tail.empty() && tail.front() == '/')
    tail.remove_prefix(1);

  const fs::path base = route.alias ? fs::path(*route.alias) : fs::path(route.root);
  std::error_code ec;
  fs::path root = fs::weakly_canonical(base, ec);
  if (ec)
    return std::nullopt;

  fs::path joined = fs::weakly_canonical(root / fs::path(tail), ec);
  if (ec)
    return std::nullopt;

  if (!std::equal(root.begin(), root.end(), joined.begin()))
    return std::nullopt;

  return joined;
}

/**************************************************** GET *************************************************************/

// trailing slash is valid for directories, missing slash for directory gets 301
HTTPResponse RequestHandler::HandleGet(const HTTPRequest& req, const RouteView& route, std::string_view remainder)
{
  const std::string_view urlPath = req.GetPath();

  std::optional<fs::path> resolved = ResolvePath(route, urlPath, remainder);
  if (!resolved)
    return HTTP::response::MakeError(Status::FORBIDDEN);

  const fs::path& p = *resolved;
  PathInfo info = InspectPath(p);
  if (!info.exists)
    return HTTP::response::MakeError(Status::NOT_FOUND);

  // ---- directory ----
  if (info.isDir)
  {
    if (!urlPath.empty() && urlPath.back() != '/')
      return HTTP::response::MakeRedirect(Status::MOVED_PERMANENTLY, std::string(urlPath) + "/");
    return HandleDirectoryGet(route, p, urlPath);
  }

  // ---- file ----
  if (!info.isFile)
    return HTTP::response::MakeError(Status::FORBIDDEN);

  std::string body;
  switch (ReadFile(p, body))
  {
    case FsResult::Ok:
      return HTTP::response::MakeFile(Status::OK, p.string(), body);
    case FsResult::PermissionDenied:
      return HTTP::response::MakeError(Status::FORBIDDEN);
    default:
      return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);
  }
  return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);
}

/**************************************************** POST ************************************************************/

// accept the body bytes and write them to a file under the root without decoding the payload
HTTPResponse RequestHandler::HandlePost(const HTTPRequest& req, const RouteView& route, std::string_view remainder)
{
  const std::string_view urlPath = req.GetPath();

  const std::string& body = req.GetBody();
  if (body.size() > route.clientMaxBody)
    return HTTP::response::MakeError(Status::PAYLOAD_TOO_LARGE);

  if (urlPath == "/")
    return HTTP::response::MakeEmpty(Status::NO_CONTENT);  // or return HTTP::response::MakeError(Status::BAD_REQUEST);

  std::optional<fs::path> resolved = ResolvePath(route, urlPath, remainder);
  if (!resolved)
    return HTTP::response::MakeError(Status::FORBIDDEN);

  const fs::path& p = *resolved;
  PathInfo info = InspectPath(p);

  if (info.exists && info.isDir)
    return HTTP::response::MakeError(Status::BAD_REQUEST);

  const fs::path parent = p.parent_path();
  if (!parent.empty())
  {
    const PathInfo parentInfo = InspectPath(parent);
    if (!parentInfo.exists || !parentInfo.isDir)
      return HTTP::response::MakeError(Status::NOT_FOUND);
  }

  const bool existed = info.exists;

  const FsResult wr = WriteFile(p, body);
  if (wr == FsResult::PermissionDenied)
    return HTTP::response::MakeError(Status::FORBIDDEN);
  if (wr != FsResult::Ok)
    return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);

  return HTTP::response::MakeEmpty(existed ? Status::NO_CONTENT : Status::CREATED);
}

/*************************************************** DELETE ***********************************************************/

HTTPResponse RequestHandler::HandleDelete(const HTTPRequest& req, const RouteView& route, std::string_view remainder)
{
  std::optional<fs::path> resolved = ResolvePath(route, req.GetPath(), remainder);
  if (!resolved)
    return HTTP::response::MakeError(Status::FORBIDDEN);

  const fs::path& p = *resolved;
  PathInfo info = InspectPath(p);

  if (!info.exists)
    return HTTP::response::MakeError(Status::NOT_FOUND);
  if (info.isDir)
    return HTTP::response::MakeError(Status::FORBIDDEN);  // or 403 CONFLICT

  const fs::path parent = p.parent_path();
  if (!parent.empty())
  {
    std::error_code ec;
    fs::file_status pst = fs::status(parent, ec);
    if (ec)
      return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);
    if (!HasWriteExecPerm(pst))
      return HTTP::response::MakeError(Status::FORBIDDEN);
  }

  std::error_code ec;
  const bool removed = fs::remove(p, ec);
  if (ec || !removed)
    return HTTP::response::MakeError(Status::INTERNAL_SERVER_ERROR);

  return HTTP::response::MakeEmpty(Status::NO_CONTENT);
}

/*************************************************** CGI ***********************************************************/

HTTPResponse RequestHandler::HandleCgi(const HTTPRequest& req, const RouteView& route, std::string_view /*remainder*/)
{
  if (req.GetBody().size() > route.clientMaxBody)
    return HTTP::response::MakeError(HTTP::Status::PAYLOAD_TOO_LARGE);

  return HTTP::response::MakeError(HTTP::Status::NOT_IMPLEMENTED);  // until CGI finished
}
