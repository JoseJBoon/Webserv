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

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <utility>

#include "Expected.hpp"
#include "Logger.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIProcess.hpp"
#include "cgi/CGIRequest.hpp"
#include "config/RouteView.hpp"
#include "config/ServerRegistry.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPStatus.hpp"
#include "router/RequestHandler.hpp"
#include "string.hpp"
#include "webserv.hpp"

/*
  Currently any url that starts with cgi-bin is considered a cgi request
  if the cgi does not resolve to a valid script than HTTP 404 should be returned.
*/

/* =============================== PUBLIC =================================== */
namespace cgi
{
  namespace
  {
    std::pair<SharedFD, SharedFD> RedirectStandardIO(const Socket& socket)
    {
      try
      {
        return {SharedFD::Dup2(socket, STDIN_FILENO), SharedFD::Dup2(socket, STDOUT_FILENO)};
      }
      catch (const std::exception& ex)
      {
        Logger::Log(LogLevel::ERROR, "Failed to redirect {} to stdin and stdout", socket);
      }
      return {};
    }

    Expected<CGIProcess, CGIErrorCode> Fork(CGIRequest&& cgi_request) noexcept
    {
      std::pair<Socket, Socket> pair;
      try
      {
        pair = Socket::SocketPair(AF_UNIX, SOCK_STREAM, 0);
      }
      catch (const std::exception& ex)
      {
        return CGIErrorCode::kSocketPairError;
      }

      CGIProcess process{::fork(), std::move(cgi_request), std::move(pair)};
      if (process.IsError())
        return CGIErrorCode::kForkError;
      return process;
    }

    std::filesystem::path GetExtensionScript(const std::map<std::string, std::filesystem::path>& extensionPaths,
                                             std::string_view target)
    {
      std::size_t delim{target.rfind(".")};
      if (delim == target.npos)
      {
        return {};
      }
      target.remove_prefix(delim);
      for (const auto& [ext, path] : extensionPaths)
      {
        if (ext == target)
        {
          return path;
        }
      }
      return {};
    }
  }  // namespace

  HTTP::Status CGIErrorCodeToHTTPCode(const CGIErrorCode errorCode)
  {
    switch (errorCode)
    {
      case CGIErrorCode::kInternalServerError:
      case CGIErrorCode::kForkError:
      case CGIErrorCode::kScriptExecveError:
      case CGIErrorCode::kSocketPairError:
      case CGIErrorCode::kScriptTimeOutError:
      case CGIErrorCode::kRedirectionError:
        return HTTP::Status::kInternalServerError;
      case CGIErrorCode::kScriptForbidden:
      case CGIErrorCode::kScriptIsDirectoryError:
      case CGIErrorCode::kScriptIsSymlinkError:
      case CGIErrorCode::kScriptMissingPermissionsError:
        return HTTP::Status::kForbidden;
      case CGIErrorCode::kScriptNotFoundError:
        return HTTP::Status::kNotFound;
      case CGIErrorCode::kNone:
        return HTTP::Status::kOk;
    }
    assert(false && "Invalid CGI error code");
    __builtin_unreachable();
  }

  Expected<std::string, CGIErrorCode> GetFullResourcePath(const std::string& resource, const IpPort& ipPort,
                                                          const std::string& hostname,
                                                          const ServerRegistry& serverRegistery) noexcept
  {
    const RouteView* route = serverRegistery.GetRouteView(ipPort.ip, ipPort.port, hostname, resource);
    if (route == nullptr)
    {
      return CGIErrorCode::kScriptNotFoundError;
    }
    std::string_view remainder = request_handler::ComputeRemainder(resource, route->locationPrefix);
    auto fullResourcePath = request_handler::ResolvePath(*route, resource, remainder);
    if (!fullResourcePath.has_value())
    {
      return CGIErrorCode::kScriptForbidden;  // TODO: or 404?
    }
    return fullResourcePath->generic_string();
  }

  // TODO: Create unit test that ensures the target won't leave the root directory
  // TODO: Name is confusing since it only has a specific use-case, and it can be private
  Expected<CGIRoute, CGIErrorCode> SetupCGIRoute(std::string_view target, const RouteView& route) noexcept
  {
    namespace fs = std::filesystem;
    namespace reqHandler = request_handler;

    std::string_view remainder = reqHandler::ComputeRemainder(target, route.locationPrefix);
    if (remainder.empty())
    {
      return CGIErrorCode::kInternalServerError;
    }
    std::optional<Path> fullScriptPath = reqHandler::ResolvePath(route, target, remainder);
    if (!fullScriptPath.has_value())
    {
      return CGIErrorCode::kScriptForbidden;
    }

    std::error_code errorCode;
    const Path& root =
        route.alias ? fs::weakly_canonical(*route.alias, errorCode) : fs::weakly_canonical(route.root, errorCode);
    if (errorCode)
    {
      return CGIErrorCode::kScriptForbidden;
    }

    const fs::perms readExecutePerms = (fs::perms::owner_exec | fs::perms::owner_read);
    Path script = *fullScriptPath;
    std::error_code error_code;
    while (script.compare(root) > 0)
    {
      fs::file_status script_status{fs::symlink_status(script, error_code)};
      if (!error_code && fs::exists(script_status) && fs::is_regular_file(script_status))
      {
        if ((script_status.permissions() & readExecutePerms) == readExecutePerms)
        {
          std::string scriptTarget = script.generic_string();
          std::string fullScriptTarget = fullScriptPath->generic_string();
          return CGIRoute{scriptTarget, scriptTarget,
                          std::string(request_handler::ComputeRemainder(fullScriptTarget, scriptTarget)), ""};
        }
        return CGIErrorCode::kScriptMissingPermissionsError;
      }
      script = script.parent_path();
    }
    return CGIErrorCode::kScriptNotFoundError;
  }

  // Expected<CGIRoute, CGIErrorCode>

  Expected<CGIProcess, CGIErrorCode> HandleCGIRequest(const HTTPRequest& httpRequest, const RouteView& route,
                                                      const ServerRegistry& serverRegistry, IpPort ipPort,
                                                      std::string_view clientInfo)
  {
    if (route.cgiExePaths.has_value())
    {
      // TODO: Check for execute and read permissions, and that it exists...
      std::filesystem::path executablePath{GetExtensionScript(*route.cgiExePaths, httpRequest.GetTarget())};
      if (!executablePath.empty())
      {
        // TODO: Check result of remainder...
        std::string_view remainder = request_handler::ComputeRemainder(httpRequest.GetPath(), route.locationPrefix);
        if (remainder.empty())
        {
          return CGIErrorCode::kScriptMissingPermissionsError;  // Should be server internal error
        }
        std::optional<std::filesystem::path> fullPath =
            request_handler::ResolvePath(route, httpRequest.GetPath(), remainder);
        if (!fullPath.has_value())
        {
          return CGIErrorCode::kScriptForbidden;
        }
        request_handler::PathInfo pathInfo = request_handler::InspectPath(*fullPath);
        if (pathInfo.statError)
        {
          return CGIErrorCode::kScriptForbidden;
        }
        else if (!pathInfo.exists)
        {
          return CGIErrorCode::kScriptNotFoundError;
        }
        else if (!pathInfo.isFile)
        {
          return CGIErrorCode::kScriptForbidden;
        }
        // TODO: has permissions check is missingo

        Logger::Log(LogLevel::LDEBUG, "cgi executable: {}", executablePath);
        CGIRoute cgiRoute{executablePath.generic_string(), *fullPath, "", ""};
        return ExecuteCGI(CGIRequest(httpRequest, cgiRoute, ipPort, clientInfo));
      }
    }

    Logger::Log(LogLevel::LDEBUG, "cgi enabled");
    auto expCgiRoute = SetupCGIRoute(httpRequest.GetPath(), route);
    if (!expCgiRoute.HasValue())
    {
      return expCgiRoute.ExtractError();
    }
    if (!expCgiRoute->resource_.empty() && expCgiRoute->resource_ != "/")
    {
      const std::string hostName(httpRequest.GetHost());
      auto fullResourcePath = GetFullResourcePath(expCgiRoute->resource_, ipPort, hostName, serverRegistry);
      if (!fullResourcePath.HasValue())
      {
        return std::move(fullResourcePath.GetError());
      }
      expCgiRoute->fullResource_ = fullResourcePath.GetValue();
    }
    return ExecuteCGI(CGIRequest(httpRequest, expCgiRoute.GetValue(), ipPort, clientInfo));
  }

  /// @brief Execute script in a new process
  Expected<CGIProcess, CGIErrorCode> ExecuteCGI(CGIRequest&& cgiRequest)
  {
    auto process = Fork(std::move(cgiRequest));
    if (!process.HasValue())
      return std::move(process.GetError());
    if (process->IsParent())
      return process.ExtractValue();

    auto std_io = RedirectStandardIO(process->GetSocket());
    if (std_io.first.GetFD() < 0 || std_io.second.GetFD() < 0)
      return CGIErrorCode::kRedirectionError;

    const char* executable = process->GetRequest().GetExecutable().data();
    const std::vector<char*> argv{ConvertToCstrVector(process->GetRequest().GetArgv())};
    const std::vector<char*> envp{ConvertToCstrVector(process->GetRequest().GetEnvp())};
    const char* path{*argv.data()};

    Logger::Log(LogLevel::LDEBUG, "Child: execve({})", path);
    if (setpgid(0, 0) == 0)  // Create own process group for cgi script
      execve(executable, argv.data(), envp.data());

    Logger::Log(LogLevel::ERROR, "Child: execve({}) failed: {}", path, errno);
    std::exit(126);
    return CGIErrorCode::kScriptExecveError;
  }
}  // namespace cgi
