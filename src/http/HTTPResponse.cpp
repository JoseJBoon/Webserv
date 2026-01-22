/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HTTPResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bewong <bewong@student.codam.nl>           +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/14 10:48:15 by bewong            #+#    #+#             */
/*   Updated: 2026/01/22 16:32:19 by bewong           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HTTPResponse.hpp"

size_t HTTPResponse::GetStatusCode(void) const
{
    return static_cast<size_t>(status_);
}

std::string_view HTTPResponse::GetReason(void) const
{
    return reason_;
}

void HTTPResponse::SetStatus(HTTP::Status status)
{
    status_ = status;
    reason_ = ToReasonPhrase(status);
}

const HTTP::Headers& HTTPResponse::GetHeaders(void) const
{
    return GetHeaders();
}
