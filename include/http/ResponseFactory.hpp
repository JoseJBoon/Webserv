/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ResponseFactory.hpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/29 19:37:20 by bewong            #+#    #+#             */
/*   Updated: 2026/01/29 19:37:20 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef RESPONSEFACTORY_HPP
#define RESPONSEFACTORY_HPP

#include <string>

#include "http/HTTPResponse.hpp"
#include "http/HTTPStatus.hpp"

namespace HTTP::response
{
  HTTPResponse MakeText(Status st, std::string body, std::string contentType = "text/plain; charset=utf-8");
  HTTPResponse MakeHTML(Status st, std::string body);
  HTTPResponse MakeEmpty(Status st);
  HTTPResponse MakeFile(Status st, const std::string& path, std::string body);
  HTTPResponse MakeError(Status st);
}  // namespace HTTP::response

#endif
