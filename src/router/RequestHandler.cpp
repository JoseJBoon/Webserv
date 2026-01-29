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

#include <cerrno>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

RequestHandler::RequestHandler(RouteView router) : route_(std::move(router)) {}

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
  return MethodNotAllowed({"Get", "Post", "Delete"});
}

/********************************************** Response helpers ******************************************************/

HTTPResponse RequestHandler::MakeError(int status)
{
  HTTPResponse res;
  res.SetHeader("Content-Type", "text/plain; charset=utf-8");
  res.SetStatus(static_cast<HTTP::Status>(status));
  res.SetBody(std::string(res.GetReason()) + "\n");
  return res;
}

/*
    HTTP/1.1 405 Method Not Allowed
    Allow: GET, HEAD, OPTIONS
    Content-Type: text/plain; charset=utf-8
    Content-Length: 23

    Method Not Allowed
*/
HTTPResponse RequestHandler::MethodNotAllowed(const std::vector<std::string>& allow)
{
  HTTPResponse res;
  res.SetStatus(HTTP::Status::METHOD_NOT_ALLOWED);

  std::string allowLine;
  for (const std::string& method : allow)
    allowLine += method + ", ";
  allowLine.pop_back();
  allowLine.pop_back();

  res.SetHeader("Allow", allowLine);
  res.SetHeader("Content-Type", "text/plain; charset=utf-8");
  res.SetBody("Method Not Allowed\n");
  return res;
}

/************************************************ Path resolve ********************************************************/

/*
    map a URL path to a filesystem path, enforce a boundary so the request can’t escape the configured root
    The result is inside route_.root
    1. client req: GET /images/logo.png
    2. route_.root = "/srv/www"
    3. result (1+2): /srv/www/images/logo.png
*/
std::string RequestHandler::ResolvePath(const std::string& path)
{
  std::string realPath = path;
  if (realPath.empty())
    realPath = "/";
  if (realPath[0] == '/')
    realPath.erase(0, 1);  // make it relative
  fs::path root = fs::absolute(route_.root).lexically_normal();
  fs::path joined = (root / realPath).lexically_normal();

  const std::string rootStr = root.string();
  const std::string joinedStr = joined.string();

  if (joinedStr.size() < rootStr.size())
    return std::string();
  if (joinedStr.compare(0, rootStr.size(), rootStr) != 0)
    return std::string();
  if (joinedStr.size() > rootStr.size())
  {
    const char sep = fs::path::preferred_separator;
    if (rootStr.back() != sep && joinedStr[rootStr.size()] != sep)
      return std::string();
  }
  return joinedStr;
}
