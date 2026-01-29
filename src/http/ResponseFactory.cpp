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
  inline HTTPResponse MakeText(HTTP::Status st, std::string_view body,
                               std::string_view ct = "text/plain; charset=utf-8")
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader("Content-Type", std::string(ct));
    r.SetBody(std::string(body));
    return r;
  }

  inline HTTPResponse MakeHtml(HTTP::Status st, std::string body)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader("Content-Type", "text/html; charset=utf-8");
    r.SetBody(std::move(body));
    return r;
  }

  inline HTTPResponse MakeFile(HTTP::Status st, const std::string& filepath, std::string body)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader("Content-Type", HTTP::wire::GetMimeType(filepath));
    r.SetBody(std::move(body));
    return r;
  }

  inline HTTPResponse MakeEmpty(HTTP::Status st)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetBody("");
    return r;
  }

  inline HTTPResponse MakeError(HTTP::Status st)
  {
    HTTPResponse r;
    r.SetStatus(st);
    r.SetHeader("Content-Type", "text/plain; charset=utf-8");
    r.SetBody(std::string(r.GetReason()) + "\n");
    return r;
  }
}  // namespace HTTP::response
