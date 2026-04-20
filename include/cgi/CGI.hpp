/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.hpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 14:56:14 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/15 14:52:02 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGI_H_
#define CGI_H_

#include <filesystem>
#include <string_view>

#include "Expected.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIProcess.hpp"
#include "config/RouteView.hpp"
#include "config/ServerRegistry.hpp"
#include "config/ServerView.hpp"
#include "http/HTTPRequest.hpp"

namespace cgi
{
  using IpPort = ServerView::IpPort;
  using Path = std::filesystem::path;

  struct CGIRoute
  {
      std::string script_;
      std::string resource_;
      std::string fullResource_;
  };

  // TODO: Delete these helper functions (unused?)
  bool inline IsChildProcessFailure(const CGIErrorCode error_code) noexcept
  {
    return error_code == CGIErrorCode::kRedirectionError || error_code == cgi::CGIErrorCode::kScriptExecveError;
  }

  int inline ChildProcessExitCode(const CGIErrorCode error_code) noexcept
  {
    if (error_code == cgi::CGIErrorCode::kScriptExecveError)
      return (errno == ENOENT) ? 127 : 126;
    return 1;
  }

  Expected<std::string, CGIErrorCode> GetFullResourcePath(const std::string& resource, const IpPort& ipPort,
                                                          const std::string& hostname,
                                                          const ServerRegistry& serverRegistery) noexcept;
  Expected<CGIRoute, CGIErrorCode> SetupCGIRoute(std::string_view target, const RouteView& route) noexcept;
  Expected<CGIProcess, CGIErrorCode> ExecuteCGI(const HTTPRequest& httpRequest, const RouteView& route,
                                                const ServerRegistry& serverRegistery, IpPort ipPort,
                                                std::string_view clientInfo);
}  // namespace cgi
#endif  // CGI_H_
