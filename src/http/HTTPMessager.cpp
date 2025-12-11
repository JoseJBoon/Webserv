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

bool HTTPMessager::Feed(const std::string& data) {}

bool HTTPMessager::HasRequest(void) const {}

HTTPRequest HTTPMessager::GetRequest(void) {}

std::string HTTPMessager::BuildResponse(const HTTPResponse& res) {}
