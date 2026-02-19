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
#include <iostream>
#include <string_view>
#include <system_error>
#include <utility>

#include "Expected.hpp"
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
  CGI::CGI(void) : CGI("cgi-bin"){};

  // TODO: Arguments need to be named better
  //         - root:    Where the scripts are located
  //         - cgi_bin: What will be compared with to the target of the HTTP request
  CGI::CGI(std::filesystem::path root, std::string_view cgi_bin)
  {
    if (cgi_bin.empty() || cgi_bin == "." || cgi_bin == "..")
      is_valid = false;

    relative_path_ = std::filesystem::relative(cgi_bin);
    if (relative_path_.empty())
      is_valid = false;

    is_valid = CacheCGIScriptPaths(root / cgi_bin);
  }

  bool CGI::IsHandledByCGI(std::string_view url) const noexcept
  {
    if (url[0] == '/')
      url.remove_prefix(1);

    Path p{url};

    std::cout << "url:  " << url << "\n";
    std::cout << "path: " << p << "\n";
    std::cout << "dir:  " << dir_name_ << "\n";
    std::cout << "pre:  " << *p.begin() << std::endl;

    if (p.empty() || p.begin()->compare(dir_name_) != 0)
      return false;
    return true;
  }

  // TODO: We got throw and Expected mixed...
  /// @brief Execute script in a new process
  /// @note Any failure after the fork process, will cause the child to throw an int with the exit code, for proper
  /// exiting of the child process.
  Expected<CGIProcess, CGIErrorCode> CGI::ExecuteCGIScript(const HTTPRequest& http_request,
                                                           std::string_view server_info, std::string_view client_info)
  {
    Path path_url{http_request.GetPath()};
    Path script{FindScript(path_url)};

    if (script.empty())
      return CGIErrorCode::kScriptNotFoundError;

    auto process = CGIProcess::Fork(CGIRequest{http_request, script, server_info, client_info});
    if (!process.HasValue() || process->IsParent())
      return process;

    auto std_io = CGIProcess::RedirectStandardIO(process->GetSocket());
    if (std_io.first.GetFD() < 0 || std_io.second.GetFD() < 0)
      throw 1;

    std::vector<char*> argv{ConvertToCstrVector(process->GetRequest().GetArgv())};
    std::vector<char*> envp{ConvertToCstrVector(process->GetRequest().GetEnvp())};

    char* path{*argv.data()};
    execve(path, argv.data(), envp.data());

    // Ensuring the sockets gets closed
    process->CloseSocket();
    std_io.first.Reset();
    std_io.second.Reset();

    throw 127;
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
    Path cgi_bin{std::filesystem::canonical(directory, error_code)};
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
    base_path_ = std::move(base);
    return true;
  }

  CGI::Path CGI::FindScript(const Path& url) noexcept
  {
    Path script{url};
    while (!script.empty())
    {
      if (cgi_script_paths_.find(script) != cgi_script_paths_.end())
        break;
      script = script.parent_path();
    }
    if (ValidateScriptState(script))
      return script;
    return Path{};
  }

  ///@brief Validate the script by checking if it still exists and has the proper execute permissions
  bool CGI::ValidateScriptState(const Path& script) noexcept
  {
    using perms = std::filesystem::perms;

    if (script.empty())
      return false;

    std::error_code error_code;
    std::filesystem::file_status script_status{std::filesystem::status(script, error_code)};
    if (error_code)
      return false;

    if (std::filesystem::exists(script_status) &&
        (script_status.permissions() & perms::owner_exec) == perms::owner_exec)
      return true;
    return false;
  }
}  // namespace cgi
