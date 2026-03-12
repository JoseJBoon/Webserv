/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGIParsingRules.hpp                                :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/29 14:09:49 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/29 14:09:50 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGIPARSINGRULES_H_
#define CGIPARSINGRULES_H_

#include <string_view>

namespace cgi
{
  bool IsToken(std::string_view token);
  bool IsQuotedString(std::string_view quoted_string);
  bool IsText(std::string_view text);
  bool IsParameter(std::string_view parameter);
  bool IsMediaType(std::string_view media_type);
  bool IsFieldContent(std::string_view field);
  bool IsLocation(std::string_view location);
}  // namespace cgi
#endif
