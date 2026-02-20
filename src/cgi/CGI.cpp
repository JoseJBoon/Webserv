/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.cpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/08 19:15:05 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/15 14:28:58 by jboon         ########   odam.nl         */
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
  CGI::CGI(void) : CGI("./cgi-bin", "cgi-bin"){};

  CGI::CGI(std::filesystem::path root, std::string_view cgi_mapping)
  {
    // if (cgi_bin.empty() || cgi_bin.compare("./", 2) || cgi_bin == "..")
    //   is_valid = false;

    cgi_mapping_ = std::filesystem::path{cgi_mapping};
    if (cgi_mapping_.empty() || cgi_mapping_ == ".")
    {
      is_valid = false;
      return;
    }

    is_valid = CacheCGIScriptPaths(root);
  }

  /// @brief Execute script in a new process
  Expected<CGIProcess, CGIErrorCode> CGI::ExecuteCGIScript(const HTTPRequest& http_request,
                                                           std::string_view server_info, std::string_view client_info)
  {
    std::string_view target_path{http_request.GetPath()};
    if (target_path[0] == '/')
      target_path.remove_prefix(1);

    Path path_url{target_path};
    Path script{FindScript(path_url)};

    if (script.empty())
      return CGIErrorCode::kScriptNotFoundError;
    if (!ValidateScriptState(cgi_root_ / script))
      return CGIErrorCode::kScriptMissingPermissionsError;

    auto process = CGIProcess::Fork(CGIRequest{http_request, script, cgi_root_ / script, server_info, client_info});
    if (!process.HasValue())
      return std::move(process.GetError());  // TODO: what is going wrong here?
    if (process->IsParent())
      return std::move(process.GetValue());

    auto std_io = CGIProcess::RedirectStandardIO(process->GetSocket());
    if (std_io.first.GetFD() < 0 || std_io.second.GetFD() < 0)
      return CGIErrorCode::kRedirectionError;

    std::vector<char*> argv{ConvertToCstrVector(process->GetRequest().GetArgv())};
    std::vector<char*> envp{ConvertToCstrVector(process->GetRequest().GetEnvp())};

    char* path{*argv.data()};
    execve(path, argv.data(), envp.data());
    Logger::Log(LogLevel::ERROR, "execve({}) failed: {}", path, errno);

    // Ensuring the sockets gets closed
    process->CloseSocket();
    std_io.first.Reset();
    std_io.second.Reset();

    return CGIErrorCode::kScriptExecveError;
  }

  bool CGI::IsEnabled(void) const noexcept
  {
    return true;  // TODO: State must be set!
  }

  bool CGI::HasError(void) const noexcept
  {
    return !is_valid;
  }

  /* =============================== PRIVATE ================================== */

  bool CGI::CacheCGIScriptPaths(Path cgi_bin) noexcept
  {
    std::error_code error_code;
    cgi_bin = std::filesystem::canonical(cgi_bin, error_code);
    if (error_code)
      return false;

    Path base{cgi_bin.parent_path()};
    for (const auto& file : std::filesystem::recursive_directory_iterator(cgi_bin, error_code))
    {
      if (error_code)
        return false;
      if (file.is_regular_file())
        cgi_script_paths_.emplace(file.path().lexically_relative(base));
    }
    cgi_root_ = std::move(base);
    return true;
  }

  CGI::Path CGI::FindScript(const Path& url) noexcept
  {
    Path script{url};
    while (!script.empty() && script != "/")
    {
      if (cgi_script_paths_.find(script) != cgi_script_paths_.end())
        return script;
      script = script.parent_path();
    }
    return Path{};
  }

  ///@brief Validate the script by checking if it still exists and has the proper execute permissions
  bool CGI::ValidateScriptState(const Path& script) noexcept
  {
    using perms = std::filesystem::perms;

    std::error_code error_code;
    std::filesystem::file_status script_status{std::filesystem::status(script, error_code)};
    if (error_code)
      return false;

    // Logger::log(LogLevel::LDEBUG, "{} {} {}", script, std::filesystem::exists(script_status),
    // script_status.permissions());
    if (std::filesystem::exists(script_status) &&
        (script_status.permissions() & perms::owner_exec) == perms::owner_exec)
      return true;
    return false;
  }
}  // namespace cgi
