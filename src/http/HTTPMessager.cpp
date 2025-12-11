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

bool HTTPMessager::feed(const std::string& data) {}

bool HTTPMessager::hasRequest(void) const {}

HTTPRequest HTTPMessager::getRequest(void) {}

std::string HTTPMessager::buildResponse(const HTTPResponse& res) {}
