/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPCookie.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/04 11:22:11 by bewong            #+#    #+#             */
/*   Updated: 2026/03/04 11:22:11 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPCOOKIE_HPP
#define HTTPCOOKIE_HPP

#include <string>
#include <map>

namespace HTTP
{
  namespace cookie
  {
    bool ParseCookieHeader(std::string_view header, std::map<std::string, std::string>* out);
  }  // namespace cookie
}  // namespace HTTP

#endif  // HTTPCOOKIE_HPP
