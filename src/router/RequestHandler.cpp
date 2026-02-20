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

#include "Logger.hpp"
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
      bool statError = false;
      std::error_code ec{};
  };

  bool HasAnyPerm(const fs::file_status& st, fs::perms owner, fs::perms group, fs::perms others)
  {
    const fs::perms p = st.permissions();
    return ((p & owner) != fs::perms::none) || ((p & group) != fs::perms::none) || ((p & others) != fs::perms::none);
  }

  bool IsPermDenied(const std::error_code& ec)
  {
    return ec == std::errc::permission_denied || ec == std::errc::operation_not_permitted;
  }

  HTTP::Status MapStatError(const std::error_code& ec)
  {
    return IsPermDenied(ec) ? HTTP::Status::FORBIDDEN : HTTP::Status::INTERNAL_SERVER_ERROR;
  }

  RouteView::MethodMask MethodToMask(std::string_view m)
  {
    if (m == "GET")
      return RouteView::MethodMask::Get;
    if (m == "POST")
      return RouteView::MethodMask::Post;
    if (m == "DELETE")
      return RouteView::MethodMask::Delete;
    return RouteView::MethodMask::None;  // unsupported by server
  }

  // https://en.cppreference.com/w/cpp/io/basic_istream/seekg -> moves the read position (get pointer) inside the input
  // stream.
  // https://en.cppreference.com/w/cpp/io/basic_istream/tellg -> returns the current position of the read pointer.
  // avoid whitespace issues of >> and single allocation

  FsResult ReadFile(const fs::path& path, std::string& out)
  {
    out.clear();
    std::error_code ec;

    fs::file_status st = fs::status(path, ec);
    if (ec)
      return IsPermDenied(ec) ? FsResult::PermissionDenied : FsResult::IOError;

    if (!HasAnyPerm(st, fs::perms::owner_read, fs::perms::group_read, fs::perms::others_read))
      return FsResult::PermissionDenied;

    std::ifstream ifs(path, std::ios::binary);
    if (!ifs)
      return FsResult::IOError;
    // count size of file
    ifs.seekg(0, std::ios::end);
    if (!ifs)
      return FsResult::IOError;

    std::streamsize size = ifs.tellg();
    if (size < 0)
      return FsResult::IOError;

    // reset pointer to beginning of file to read it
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
    // Parent directory checks: need write+exec on parent to create a file.
    fs::path parent = path.parent_path();
    if (!parent.empty())
    {
      fs::file_status pst = fs::status(parent, ec);
      if (ec)
        return IsPermDenied(ec) ? FsResult::PermissionDenied : FsResult::IOError;

      if (!HasAnyPerm(pst, fs::perms::owner_write, fs::perms::group_write, fs::perms::others_write) ||
          !HasAnyPerm(pst, fs::perms::owner_exec, fs::perms::group_exec, fs::perms::others_exec))
        return FsResult::PermissionDenied;
    }

    if (fs::exists(path, ec))
    {
      if (ec)
        return IsPermDenied(ec) ? FsResult::PermissionDenied : FsResult::IOError;

      fs::file_status fst = fs::status(path, ec);
      if (ec)
        return IsPermDenied(ec) ? FsResult::PermissionDenied : FsResult::IOError;
      if (!HasAnyPerm(fst, fs::perms::owner_write, fs::perms::group_write, fs::perms::others_write))
        return FsResult::PermissionDenied;
    }
    else
      ec.clear();

    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs)
      return FsResult::IOError;

    ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
    if (!ofs)
      return FsResult::IOError;

    return FsResult::Ok;
  }

  /*
    https://man7.org/linux/man-pages/man2/rename.2.html
    https://lwn.net/Articles/457667/
    https://queue.acm.org/detail.cfm?id=2801719
  */
  FsResult MoveTempIntoPlace(const fs::path& tmp, const fs::path& target, bool targetExisted)
  {
    std::error_code ec;

    if (targetExisted)
    {
      fs::remove(target, ec);
      if (ec)
        return IsPermDenied(ec) ? FsResult::PermissionDenied : FsResult::IOError;
      ec.clear();
    }

    fs::rename(tmp, target, ec);
    if (!ec)
      return FsResult::Ok;

    // best-effort cleanup
    std::error_code ec2;
    fs::remove(tmp, ec2);

    return IsPermDenied(ec) ? FsResult::PermissionDenied : FsResult::IOError;
  }

  /*
  GET /images/
    ↓
    Resolve path → is directory?
    ↓ YES
    TryServeIndex
        ↓
        Exists? → serve file
        Missing? → nullopt
    ↓
    MakeAutoIndex
        ↓
        autoindex ON? → generate HTML
        autoindex OFF? → 403
  */
  FsResult FinalizeBodyToPath(const HTTPRequest& req, const fs::path& target, bool existed)
  {
    if (const std::optional<fs::path>& tmpOpt = req.GetBodyFilePath(); tmpOpt)
      return MoveTempIntoPlace(*tmpOpt, target, existed);

    return WriteFile(target, req.GetBody());
  }

  PathInfo InspectPath(const fs::path& path)
  {
    PathInfo info;
    info.exists = fs::exists(path, info.ec);
    if (info.ec)
    {
      info.statError = true;
      return info;
    }
    if (!info.exists)
      return info;

    info.isDir = fs::is_directory(path, info.ec);
    if (info.ec)
    {
      info.statError = true;
      return info;
    }

    info.isFile = fs::is_regular_file(path, info.ec);
    if (info.ec)
    {
      info.statError = true;
      return info;
    }

    return info;
  }

  std::optional<HTTPResponse> ValidatePostTarget(const fs::path& p, const PathInfo& info)
  {
    if (info.statError)
      return HTTP::response::MakeError(MapStatError(info.ec));
    if (info.exists && info.isDir)
      return HTTP::response::MakeError(HTTP::Status::BAD_REQUEST);
    if (info.exists && !info.isFile && !info.isDir)
      return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);

    const fs::path parent = p.parent_path();
    if (!parent.empty())
    {
      const PathInfo parentInfo = InspectPath(parent);
      if (parentInfo.statError)
        return HTTP::response::MakeError(MapStatError(parentInfo.ec));
      if (!parentInfo.exists || !parentInfo.isDir)
        return HTTP::response::MakeError(HTTP::Status::NOT_FOUND);
    }

    return std::nullopt;
  }

  std::optional<HTTPResponse> FsToHTTP(FsResult r)
  {
    switch (r)
    {
      case FsResult::Ok:
        return std::nullopt;
      case FsResult::PermissionDenied:
        return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);
      case FsResult::IOError:
      default:
        return HTTP::response::MakeError(HTTP::Status::INTERNAL_SERVER_ERROR);
    }
  }

  std::optional<HTTPResponse> FailIfStatError(const PathInfo& info)
  {
    if (!info.statError)
      return std::nullopt;
    return HTTP::response::MakeError(MapStatError(info.ec));
  }

  void CleanupTempOnFailure(const HTTPRequest& req)
  {
    if (const auto& tmp = req.GetBodyFilePath(); tmp)
    {
      std::error_code ec;
      fs::remove(*tmp, ec);
    }
  }

  std::string BuildAllowHeader(RouteView::MethodMask mask)
  {
    std::string out;
    auto add = [&](const char* s)
    {
      if (!out.empty())
        out += ", ";
      out += s;
    };

    if (Has(mask, RouteView::MethodMask::Get))
      add("GET");
    if (Has(mask, RouteView::MethodMask::Post))
      add("POST");
    if (Has(mask, RouteView::MethodMask::Delete))
      add("DELETE");
    return out;
  }

  // Directory request -> check index; index missing + autoindex enabled -> listing; index missing + autoindex disabled
  // -> 403
  std::optional<HTTPResponse> TryServeIndex(const RouteView& route, const fs::path& dirFsPath)
  {
    fs::path idx = dirFsPath / route.index;
    PathInfo idxInfo = InspectPath(idx);

    if (idxInfo.statError)
      return HTTP::response::MakeError(MapStatError(idxInfo.ec));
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

  /*
  iterate over directory and make a listing --> build HTML --> return response
  e.g. dirFsPath = "/var/www/html/files/"; urlPath = "/files/"

  <!doctype html>
    <title>Index of /files/</title>
    <h1>Index of /files/</h1>
    <ul>
    <li><a href='../'>../</a></li>  //                      --> /files/ is not '/'
    <li><a href='/files/report.pdf'>report.pdf</a></li>  //  /files/report.pdf
    <li><a href='/files/image.png'>image.png</a></li>    //  /files/image.png
    <li><a href='/files/docs/'>docs/</a></li>            //  /files/docs/
  </ul></body></html>
  */
  HTTPResponse MakeAutoIndex(const RouteView& route, const fs::path& dirFsPath, std::string_view urlPath)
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

    fs::directory_iterator it(dirFsPath, ec);
    if (ec)
      return HTTP::response::MakeError(IsPermDenied(ec) ? HTTP::Status::FORBIDDEN
                                                        : HTTP::Status::INTERNAL_SERVER_ERROR);

    for (; it != fs::directory_iterator(); it.increment(ec))
    {
      if (ec)
        break;
      const std::string name = it->path().filename().string();
      bool isDir = it->is_directory(ec);
      if (ec)
      {
        ec.clear();
        isDir = false;
      }
      std::string href(urlPath);
      if (!href.empty() && href.back() != '/')  // If directory URL doesn't end with /, browser treats it like file.
        href.push_back('/');
      href += name;
      if (isDir)
        href.push_back('/');
      html << "<li><a href='" << href << "'>" << name << (isDir ? "/" : "") << "</a></li>";
    }
    if (ec)
      return HTTP::response::MakeError(IsPermDenied(ec) ? HTTP::Status::FORBIDDEN
                                                        : HTTP::Status::INTERNAL_SERVER_ERROR);
    html << "</ul></body></html>";
    return HTTP::response::MakeHTML(HTTP::Status::OK, html.str());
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
  const RouteView::MethodMask method = MethodToMask(request.GetMethodString());

  if (method == RouteView::MethodMask::None)
    return HTTP::response::MakeError(Status::NOT_IMPLEMENTED);

  if (!Has(route.allowedMask, method))
  {
    HTTPResponse res = HTTP::response::MakeError(Status::METHOD_NOT_ALLOWED);
    res.SetHeader("Allow", BuildAllowHeader(route.allowedMask));
    return res;
  }

  const std::string_view urlPath = request.GetPath();
  if ((method == RouteView::MethodMask::Post || method == RouteView::MethodMask::Delete) && urlPath.size() > 1 &&
      urlPath.back() == '/')
    return HTTP::response::MakeError(Status::BAD_REQUEST);

  if (method == RouteView::MethodMask::Get)
    return HandleGet(request, route, remainder);
  if (method == RouteView::MethodMask::Post)
    return HandlePost(request, route, remainder);
  if (method == RouteView::MethodMask::Delete)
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
  if (auto err = FailIfStatError(info))
    return *err;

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
  FsResult r = ReadFile(p, body);
  if (auto err = FsToHTTP(r))
    return *err;

  return HTTP::response::MakeFile(Status::OK, p.string(), body);
}

/**************************************************** POST ************************************************************/

// accept the body bytes and write them to a file under the root without decoding the payload
// test with : curl -i -X POST http://127.0.0.1:8080/b \ --data-binary @./www/a
// for overwrite : printf "B" > ./www/a  curl - i -X POST http://127.0.0.1:8080/a --data-binary @./www/a

HTTPResponse RequestHandler::HandlePost(const HTTPRequest& req, const RouteView& route, std::string_view remainder)
{
  const std::string_view urlPath = req.GetPath();

  if (!req.GetBodyFilePath() && req.GetBody().size() > route.clientMaxBody)
    return HTTP::response::MakeError(HTTP::Status::PAYLOAD_TOO_LARGE);

  if (urlPath == "/")
    return HTTP::response::MakeError(HTTP::Status::BAD_REQUEST);

  std::optional<fs::path> resolved = ResolvePath(route, urlPath, remainder);
  if (!resolved)
    return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);

  const fs::path& p = *resolved;
  const PathInfo info = InspectPath(p);

  if (std::optional<HTTPResponse> bad = ValidatePostTarget(p, info))
    return std::move(*bad);

  const bool existed = info.exists;

  const FsResult r = FinalizeBodyToPath(req, p, existed);

  if (req.GetBodyFilePath())
    Logger::Log(LogLevel::INFO, "Finalizing from temp {}", req.GetBodyFilePath()->string());

  if (auto err = FsToHTTP(r))
  {
    CleanupTempOnFailure(req);
    return *err;
  }

  return HTTP::response::MakeEmpty(existed ? HTTP::Status::NO_CONTENT : HTTP::Status::CREATED);
}

/*************************************************** DELETE ***********************************************************/

HTTPResponse RequestHandler::HandleDelete(const HTTPRequest& req, const RouteView& route, std::string_view remainder)
{
  std::optional<fs::path> resolved = ResolvePath(route, req.GetPath(), remainder);
  if (!resolved)
    return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);

  const fs::path& p = *resolved;
  PathInfo info = InspectPath(p);

  if (auto err = FailIfStatError(info))
    return *err;

  if (!info.exists)
    return HTTP::response::MakeError(HTTP::Status::NOT_FOUND);

  if (info.isDir || !info.isFile)
    return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);

  std::error_code ec;
  const bool removed = fs::remove(p, ec);

  if (ec)
  {
    if (IsPermDenied(ec))
      return HTTP::response::MakeError(HTTP::Status::FORBIDDEN);
    return HTTP::response::MakeError(HTTP::Status::INTERNAL_SERVER_ERROR);
  }

  if (!removed)
    return HTTP::response::MakeError(HTTP::Status::NOT_FOUND);

  return HTTP::response::MakeEmpty(HTTP::Status::NO_CONTENT);
}

/*************************************************** CGI ***********************************************************/

HTTPResponse RequestHandler::HandleCgi(const HTTPRequest& req, const RouteView& route, std::string_view /*remainder*/)
{
  if (req.GetBody().size() > route.clientMaxBody)
    return HTTP::response::MakeError(HTTP::Status::PAYLOAD_TOO_LARGE);

  return HTTP::response::MakeError(HTTP::Status::NOT_IMPLEMENTED);  // until CGI finished
}
