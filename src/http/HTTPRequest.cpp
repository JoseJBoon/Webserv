/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPRequest.cpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/12 12:14:12 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/19 12:25:26 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPRequest.hpp"
#include "http/HTTPTypes.hpp"

#include <vector>

// | Input      | Normalized |
// | ---------- | ---------- |
// | //         | /          | collapse repeated /
// | /./        | /          | remove . segments
// | /a/./b     | /a/b       |
// | /a/b/../c  | /a/c       |resolve .. by popping
// | /a/b/..    | /a         |
// | /a/../../x | reject     | if .. go above root -> false

std::string HTTPRequest::NormalizePath(std::string_view in, std::string& out)
{
	out.clear();

	if (in.empty())
	{
		out = "/";
		return true;
	}
	
	// preserve the trailing slash if the raw path end with '/'
	const bool keepTrailing = (in.size() > 1 && in.back() == '/');

	std::vector<std::string_view> segments;
	segments.reserve(8);

	std::size_t i = 0;
	// TODO: will we enfore leading slash -> absolute paths
	// if yes, if (in[0] != '/) return false;
	
}

/************************************************** Getter ***********************************************************/

HTTP::Method HTTPRequest::GetMethod(void) const
{
	return method_;
}

std::string_view HTTPRequest::GetMethodString(void) const
{
	return HTTP::MethodToString(GetMethod());
}

std::string_view HTTPRequest::GetUri(void) const
{
	return uri_;
}

std::string_view HTTPRequest::GetQuery(void) const
{
	return query_;
}

/************************************************** Setter ***********************************************************/

void HTTPRequest::SetMethod(HTTP::Method method)
{
	method_ = method;
}

void HTTPRequest::SetTarget(std::string_view target)
{
	target_.assign(target); // store the whole request
	const size_t q = target_.find('?');
	if (q == std::string::npos)
	{
		uri_ = target_;
		query_.clear();
	}
	else
	{
		uri_.assign(target_, 0, q);
		query_.assign(target, q + 1)
	}
}

void HTTPRequest::SetMethod(std::string_view method)
{
	method_ = HTTP::StringToMethod(method);
}


void HTTPRequest::SetComplete(bool complete)
{
	isComplete_ = complete;
}

bool HTTPRequest::IsComplete(void) const
{
	return isComplete_;
}


