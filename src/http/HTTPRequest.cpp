/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/12 12:14:12 by bewong            #+#    #+#             */
/*   Updated: 2025/12/29 13:13:12 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPRequest.hpp"
#include "http/HTTPTypes.hpp"

#include <vector>
#include "Logger.hpp"

// | Input      | Normalized |
// | ---------- | ---------- |
// | //         | /          | collapse repeated /
// | /./        | /          | remove . segments
// | /a/./b     | /a/b       |
// | /a/b/../c  | /a/c       |resolve .. by popping
// | /a/b/..    | /a         |
// | /a/../../x | reject     | if .. go above root -> false

bool HTTPRequest::NormalizePath(std::string_view in, std::string& out)
{
	out.clear();

    // TODO: will we enfore leading slash -> absolute paths
	if (in.empty() || in[0] != '/')
	{
        if (in.empty()) {
            out = "/";
            Logger::Log(LogLevel::LDEBUG, "NormalizePath: Empty input path");
        } else {
            Logger::Log(LogLevel::LDEBUG, "NormalizePath: Path must be absolute (start with /): \"{}\"", in);
        }
        return false;
    }

	// preserve the trailing slash if the raw path end with '/'
	const bool keepTrailing = (in.size() > 1 && in.back() == '/');

	std::vector<std::string_view> segments;
	segments.reserve(8);

	std::size_t segStart = 0;
	while (segStart < in.size())
	{
		while (segStart < in.size() && in[segStart] == '/')
            ++segStart;

        if (segStart >= in.size())
            break;

        std::size_t segEnd = segStart;
        while (segEnd < in.size() && in[segEnd] != '/')
            ++segEnd;
		// const std::size_t len = segEnd - segStart;
		std::string_view segment = in.substr(segStart, segEnd - segStart);

		if (segment == ".")
            ; //ignore /a/./b/ -> /a/b/
		else if (segment == "..")
		{
			if (segments.empty())
            {
                Logger::Log(LogLevel::WARNING, "NormalizePath: Path traversal above root: \"{}\"", in);
                return false; // Reject paths that go above root
            } //for server reject it (403/400)
			segments.pop_back(); // /a/b/../c -> /a/b/c
		}
		else
			segments.push_back(segment);
		segStart = segEnd;
	}
	out.push_back('/');
	for (std::size_t k = 0; k < segments.size(); ++k)
	{
		out.append(segments[k].data(), segments[k].size());
		if (k + 1 < segments.size())
			out.push_back('/');
	}
	if (keepTrailing && out.size() > 1)
    {
        out.push_back('/');
    }
    return true;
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
		query_.assign(target, q + 1);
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
