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

#include <optional>
#include <string>
#include <string_view>

namespace cgi
{
  struct Status
  {
      int status_code;
      std::string reason;
  };

  bool IsToken(std::string_view token);
  bool IsQuotedString(std::string_view quoted_string);
  bool IsParameter(std::string_view parameter);
  bool IsMediaType(std::string_view media_type);
  std::optional<Status> ParseStatus(std::string_view status);
}  // namespace cgi
#endif
