/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HTTPMessager.hpp                                   :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/12/02 15:29:51 by bewong        #+#    #+#                 */
/*   Updated: 2025/12/02 15:29:51 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPMESSAGER_HPP
#define HTTPMESSAGER_HPP

#include <string>

#include "HTTPParser.hpp"

class HTTPMessager
{
  public:
    bool Feed(const std::string& data);
    bool HasRequest(void) const;

    HTTPRequest GetRequest(void);
    static std::string BuildResponse(const HTTPResponse& res);

  private:
    HTTPParser parser_;
    bool ready_ = false;
};

#endif  // HTTPMESSAGER_HPP_
