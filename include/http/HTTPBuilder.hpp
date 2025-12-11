/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPBuilder.hpp                                    :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/11 14:46:58 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/11 15:03:41 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPBUILDER_HPP
#define HTTPBUILDER_HPP

#include <string>

struct HTTPResponse;

// HTTPTypes.hpp   ← all structs, enums, constants
// HTTPUtils.hpp   ← helper functions
// HTTPParser.hpp  ← parsing logic
// HTTPBuilder.hpp ← response building
// HTTPMessager.hpp← glue for connection

class HTTPBuilder
{
	public:
		std::string build(const HTTPResponse& res);
};

#endif //HTTPBUILD_HPP



