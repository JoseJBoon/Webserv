/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.cpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/08 19:15:05 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/29 09:06:36 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CGI.hpp"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <optional>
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

    std::filesystem::path GetExtensionScript(
        const std::map<std::string, std::filesystem::path, std::less<>>& extensionPaths, std::string_view target)
    {
      std::size_t delim{target.rfind(".")};
      if (delim == target.npos)
      {
        return {};
      }
      target.remove_prefix(delim);

      auto it = extensionPaths.find(std::string(target));
      if (it == extensionPaths.end())
      {
        return {};
      }
      return it->second;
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

    std::optional<Path> fullResourcePath = request_handler::ResolvePath(*route, resource);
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

    std::optional<Path> fullScriptPath = reqHandler::ResolvePath(route, target);
    if (!fullScriptPath.has_value())
    {
      return CGIErrorCode::kScriptForbidden;
    }

    std::error_code errorCode;
    const Path& root = route.alias ? fs::weakly_canonical(*route.alias, errorCode)
                                   : fs::weakly_canonical(route.root / route.locationPrefix, errorCode);
    if (errorCode)
    {
      return CGIErrorCode::kScriptForbidden;
    }

    const fs::perms readExecuteOwnerPerms = (fs::perms::owner_exec | fs::perms::owner_read);
    const fs::perms readExecuteGroupPerms = (fs::perms::group_exec | fs::perms::group_read);
    Path script = *fullScriptPath;
    std::error_code error_code;
    while (script.compare(root) > 0)
    {
      fs::file_status script_status{fs::symlink_status(script, error_code)};
      if (!error_code && fs::exists(script_status) && fs::is_regular_file(script_status))
      {
        if ((script_status.permissions() & readExecuteOwnerPerms) == readExecuteOwnerPerms ||
            (script_status.permissions() & readExecuteGroupPerms) == readExecuteGroupPerms)
        {
          std::string scriptTarget = script.generic_string();
          std::string fullScriptTarget = fullScriptPath->generic_string();
          return CGIRoute{scriptTarget, scriptTarget,
                          std::string(request_handler::ComputeRouteTail(fullScriptTarget, scriptTarget)), ""};
        }
        return CGIErrorCode::kScriptMissingPermissionsError;
      }
      script = script.parent_path();
    }
    return CGIErrorCode::kScriptNotFoundError;
  }

  Expected<CGIProcess, CGIErrorCode> HandleCgiExtension(const HTTPRequest& httpRequest, const RouteView& route,
                                                        IpPort ipPort, std::string_view clientInfo)
  {
    std::filesystem::path executablePath{GetExtensionScript(*route.cgiExePaths, httpRequest.GetTarget())};
    if (executablePath.empty())
    {
      return CGIErrorCode::kNone;
    }

    std::optional<std::filesystem::path> fullPath = request_handler::ResolvePath(route, httpRequest.GetPath());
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
    else if (!pathInfo.isFile || !pathInfo.canRead || !pathInfo.canExecute)
    {
      return CGIErrorCode::kScriptForbidden;
    }
    CGIRoute cgiRoute{executablePath.generic_string(), *fullPath, "", ""};
    return ExecuteCGI(CGIRequest(httpRequest, cgiRoute, ipPort, clientInfo, route));
  }

  Expected<CGIProcess, CGIErrorCode> HandleCgi(const HTTPRequest& httpRequest, const RouteView& route,
                                               const ServerRegistry& serverRegistry, IpPort ipPort,
                                               std::string_view clientInfo)
  {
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
    return ExecuteCGI(CGIRequest(httpRequest, expCgiRoute.GetValue(), ipPort, clientInfo, route));
  }

  Expected<CGIProcess, CGIErrorCode> DispatchCGIHandler(const HTTPRequest& httpRequest, const RouteView& route,
                                                        const ServerRegistry& serverRegistry, IpPort ipPort,
                                                        std::string_view clientInfo)
  {
    if (route.cgiExePaths.has_value())
    {
      Expected<CGIProcess, CGIErrorCode> process = HandleCgiExtension(httpRequest, route, ipPort, clientInfo);
      if (process.HasValue())
      {
        return process.ExtractValue();
      }
      if (process.GetError() != CGIErrorCode::kNone)
      {
        return process.ExtractError();
      }
    }

    if (route.cgi)
    {
      return HandleCgi(httpRequest, route, serverRegistry, ipPort, clientInfo);
    }

    return CGIErrorCode::kNone;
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
