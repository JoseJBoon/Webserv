/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPMessager.cpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/09 17:28:14 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/09 17:28:14 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */


#include "HTTPMessager.hpp"
#include <algorithm>

void  setHeader(HTTPHeaders& headers, const std::string& name, const std::string& value)
{
  headers[name] = value;
}

std::string getHeader(const HTTPHeaders& headers, const std::string& name)
{
  auto it = headers.find(name);
  return (it != headers.end() ? it->second() : " ");
}

bool hasHeader(const HTTPHeaders& headers, const std::string& name)
{
  return (headers.find(name) != headers.end());
}
