/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ResponseFactory.cpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/29 19:39:29 by bewong            #+#    #+#             */
/*   Updated: 2026/01/29 19:39:29 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/ResponseFactory.hpp"
#include "http/HTTPUtils.hpp"

namespace HTTP::response
{
  HTTPResponse MakeText(HTTP::Status st, std::string body,
                               std::string_view ct)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader(kDefaultCTHeader,ct);
    r.SetBody(std::move(body));
    return r;
  }

  HTTPResponse MakeHTML(HTTP::Status st, std::string body)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader(kDefaultCTHeader, kDefaultHTMLCT);
    r.SetBody(std::move(body));
    return r;
  }

  HTTPResponse MakeFile(HTTP::Status st, const std::string& filepath, std::string body)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader(kDefaultCTHeader, HTTP::wire::GetMimeType(filepath));
    r.SetBody(std::move(body));
    return r;
  }

  HTTPResponse MakeEmpty(HTTP::Status st)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetBody("");
    return r;
  }

  HTTPResponse MakeError(HTTP::Status st)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader(kDefaultCTHeader, kDefaultCT);
    r.SetBody(std::string(r.GetReason()) + "\n");
    return r;
  }

  HTTPResponse MakeRedirect(HTTP::Status st, std::string location)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader("Location", location);
    r.SetBody("");
    return r;
  }

  HTTPResponse MakeRedirectPermanent(std::string location)
  {
    return MakeRedirect(HTTP::Status::MOVED_PERMANENTLY, std::move(location));
  }

//   HTTPResponse FromCGI(const CGIResponse& cgi){}; // TODO

}  // namespace HTTP::response
