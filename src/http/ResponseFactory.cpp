/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   ResponseFactory.cpp                                :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/03/17 10:04:35 by bewong        #+#    #+#                 */
/*   Updated: 2026/03/17 10:04:35 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/ResponseFactory.hpp"

#include <string>

#include "http/HTTPStatus.hpp"
#include "http/HTTPUtils.hpp"
#include "http/ResponseFactory.hpp"

namespace HTTP::response
{
  namespace
  {
    HTTPResponse MakeTypedResponse(HTTP::Status st, std::string body, std::string_view contentType)
    {
      HTTPResponse r(st, std::move(body));
      r.SetHeader(kDefaultCTHeader, contentType.empty() ? kDefaultCT : contentType);
      return r;
    }
  }  // namespace

  HTTPResponse MakeText(HTTP::Status st, std::string body, std::string_view content_type)
  {
    return MakeTypedResponse(st, std::move(body), content_type);
  }

  HTTPResponse MakeHTML(HTTP::Status st, std::string body)
  {
    return MakeTypedResponse(st, std::move(body), kDefaultHTMLCT);
  }

  HTTPResponse MakeFile(HTTP::Status st, const std::string& filepath, std::string body)
  {
    HTTPResponse r = MakeTypedResponse(st, std::move(body), HTTP::wire::GetMimeType(filepath));

    const std::string last_modified = HTTP::wire::GetLastModifiedHttpDate(filepath);
    if (!last_modified.empty())
      r.SetHeader("Last-Modified", last_modified);

    return r;
  }

  HTTPResponse MakeEmpty(HTTP::Status st)
  {
    return HTTPResponse(st, "");
  }

  HTTPResponse MakeError(HTTP::Status st)
  {
    HTTPResponse r(st, "");
    r.SetHeader(kDefaultCTHeader, kDefaultCT);
    r.SetBody(std::to_string(static_cast<int>(st)) + " " + std::string(r.GetReason()) + "\n");
    return r;
  }

  HTTPResponse MakeRedirect(HTTP::Status st, std::string location)
  {
    HTTPResponse r(st, "");
    r.SetHeader(kDefaultCTHeader, kDefaultCT);
    r.SetHeader("Location", std::move(location));
    r.SetBody(std::string(r.GetReason()) + "\n");
    return r;
  }

  HTTPResponse MakeRedirectPermanent(std::string location)
  {
    return MakeRedirect(HTTP::Status::kMovedPermanently, std::move(location));
  }
}  // namespace HTTP::response
