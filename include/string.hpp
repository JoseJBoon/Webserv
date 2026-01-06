/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   string.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.ccodam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/22 16:23:40 by jboon         #+#    #+#                 */
/*   Updated: 2025/12/22 16:26:05 by jboon         ########   codam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <string_view>
#include <string>

namespace String
{
  bool IsDigitOnly(const char* s);
  bool IsEmptyOrNull(const char* s);
  std::string_view Trim(std::string_view str);
  std::string ToLower(std::string_view str);
  void ToLowerInPlace(std::string& s);
  void AppendHex(std::string& result, unsigned char c);
  bool starts_with(std::string_view s, std::string_view prefix);
}  // namespace String
