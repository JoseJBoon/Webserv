/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.cpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/08 19:15:05 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/24 10:54:44 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CGI.hpp"

#include <csignal>
#include <cstdio>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <utility>

#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIProcess.hpp"
#include "cgi/CGIRequest.hpp"
#include "http/HTTPRequest.hpp"
#include "string.hpp"
#include "webserv.hpp"

/*
  Currently any url that starts with cgi-bin is considered a cgi request
  if the cgi does not resolve to a valid script than HTTP 404 should be returned.
*/

/* =============================== PUBLIC =================================== */
namespace cgi
{
  Expected<CGIRoute, CGIErrorCode> SetupCGIRoute(const Path& url, const Path& root) noexcept
  {
    namespace fs = std::filesystem;

    Path script{url};
    std::error_code error_code;
    while (!script.empty() && script != root)
    {
      if (fs::is_symlink(script, error_code))
      {
        return CGIErrorCode::kScriptIsSymlinkError;  // TODO: allow for symlinks that are still within the root
      }

      fs::file_status script_status{fs::status(script, error_code)};
      if (!error_code || !fs::exists(script_status))
      {
        if (fs::is_regular_file(script_status))
        {
          if ((script_status.permissions() & fs::perms::owner_exec) == fs::perms::owner_exec)
          {
            return CGIRoute{script, fs::relative(url, script), ""};
          }
          return CGIErrorCode::kScriptMissingPermissionsError;
        }
      }
      script = script.parent_path();
    }
    return CGIErrorCode::kScriptNotFoundError;
  }

  // request, route,
  /// @brief Execute script in a new process
  Expected<CGIProcess, CGIErrorCode> ExecuteCGI(const HTTPRequest& http_request, Route route,
                                                std::string_view server_info, std::string_view client_info)
  {
    auto cgi_route = SetupCGIRoute(route.root / http_request.GetPath(), "root");
    if (cgi_route.HasValue())
      return std::move(cgi_route.GetError());

    // Find resource location block

    auto process = CGIProcess::Fork(CGIRequest{http_request, cgi_route.GetValue(), server_info, client_info});
    if (!process.HasValue())
      return std::move(process.GetError());
    if (process->IsParent())
      return std::move(process.GetValue());

    auto std_io = CGIProcess::RedirectStandardIO(process->GetSocket());
    if (std_io.first.GetFD() < 0 || std_io.second.GetFD() < 0)
      return CGIErrorCode::kRedirectionError;

    std::vector<char*> argv{ConvertToCstrVector(process->GetRequest().GetArgv())};
    std::vector<char*> envp{ConvertToCstrVector(process->GetRequest().GetEnvp())};

    const char* path{*argv.data()};
    execve(path, argv.data(), envp.data());
    Logger::Log(LogLevel::ERROR, "execve({}) failed: {}", path, errno);

    // Ensuring the sockets gets closed
    process->CloseSocket();
    std_io.first.Reset();
    std_io.second.Reset();

    return CGIErrorCode::kScriptExecveError;
  }
}  // namespace cgi
