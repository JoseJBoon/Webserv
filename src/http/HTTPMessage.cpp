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

#include "HTTPMessage.hpp"

HTTPMessage::HTTPMessage(HTTPMessage&& other) noexcept
{
  
}

HTTPMessage::HTTPMessage& operator=(HTTPMessage&& other) noexcept
{

}

const std::string& GetVersion(void) const
{

}

const HTTPHeaders& GetHeaders(void) const
{

}

std::string GetHeader(const std::string& name) const
{

}

const std::string& GetBody(void) const
{

}

void SetVersion(const std::string& ver)
{

}
void SetBody(const std::string& body)
{

}
void SetHeader(const std::string& name, const std::string& value)
{

}
void AddHeader(const std::string& name, const std::string& value)
{

}
void RemoveHeader(const std::string& name)
{

}

bool HasHeader(const std::string& name) const
{

}
