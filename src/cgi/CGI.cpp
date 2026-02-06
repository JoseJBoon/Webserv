/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.cpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/08 19:15:05 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/12 00:33:22 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CGI.hpp"

#include <csignal>
#include <cstdio>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <unordered_map>

#include "cgi/CGIProcess.hpp"
#include "http/HTTPRequest.hpp"
#include "string.hpp"
#include "webserv.hpp"

/*
  Currently any url that starts with cgi-bin is considered a cgi request
  if the cgi does not resolve to a valid script than HTTP 404 should be returned.
*/

/* =============================== PUBLIC =================================== */

bool CGI::IsHandledByCGI(std::string_view url) const noexcept
{
  Path p{url};
  if (p.empty() || p.begin()->compare(dir_name_) != 0)
    return false;
  return true;
}

/// @brief Execute script in a new process
CGIProcess CGI::ExecuteCGIScript(const HTTPRequest& http_request, std::string_view server_info,
                                 std::string_view client_info)
{
  Path path_url{http_request.GetPath()};
  Path script{FindScript(path_url)};

  if (script.empty())
    return CGIProcess::ScriptNotFound();

  CGIRequest cgi_request{http_request, script, server_info, client_info};
  CGIProcess process{CGIProcess::Fork(std::move(cgi_request))};
  if (process.IsParent())
    return process;

  auto std_io = CGIProcess::RedirectStandardIO(process.GetSocket());
  if (std_io.first.GetFD() < 0 || std_io.second.GetFD() < 0)
    throw 1;

  std::vector<char*> argv{ConvertToCstrVector(process.GetRequest().GetArgv())};
  std::vector<char*> envp{ConvertToCstrVector(process.GetRequest().GetEnvp())};

  char* path{*argv.data()};
  execve(path, argv.data(), envp.data());

  // Ensuring the sockets gets closed
  process.CloseSocket();
  std_io.first.Reset();
  std_io.second.Reset();
  // TODO: instead of exit throw an exception that will return all the way to main and have it exit there (might be
  // confusing)
  // std::exit(EXIT_FAILURE);
  throw 127;
  return CGIProcess::ScriptUnableToRun();
}

/* =============================== PRIVATE ================================== */

bool CGI::CacheCGIScriptPaths(std::string_view directory)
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

CGI::Path CGI::FindScript(const Path& url)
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
bool CGI::ValidateScriptState(const Path& script)
{
  using perms = std::filesystem::perms;

  if (script.empty())
    return false;

  std::error_code error_code;
  std::filesystem::file_status script_status{std::filesystem::status(script, error_code)};
  if (error_code)
    return false;

  if (std::filesystem::exists(script_status) && (script_status.permissions() & perms::owner_exec) == perms::owner_exec)
    return true;
  return false;
}

struct cgi_configuration
{
    bool cgi_enabled = false;
    std::filesystem::path cgi_root;
    std::filesystem::path location_root;
    std::unordered_map<std::string, std::filesystem::path> cgi_alias;
}
