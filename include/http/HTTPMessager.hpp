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

#include "HTTPBuilder.hpp"
#include "HTTPParser.hpp"

class HTTPMessager
{
  public:
    bool feed(const std::string& data);
    bool hasRequest(void) const;

    HTTPRequest getRequest(void);
    std::string buildResponse(const HTTPResponse& res);

  private:
    HTTPParser parser_;
    HTTPBuilder builder_;
    bool ready_ = false;
};

#endif  // HTTPMESSAGER_HPP_
