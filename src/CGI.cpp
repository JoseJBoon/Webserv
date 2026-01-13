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

#include "CGI.hpp"

#include <unistd.h>

#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#include "http/HTTPRequest.hpp"
#include "io/Socket.hpp"
#include "webserv.hpp"

/*
  Currently any url that starts with cgi-bin is considered a cgi request
  if the cgi does not resolve to a valid script than HTTP 404 should be returned.
*/

/* =============================== PUBLIC =================================== */

bool CGI::IsCGIRequest(std::string_view url)
{
  Path p{url};
  if (p.empty() || p.begin()->compare(dir_name_) != 0)
    return false;
  return true;
}

/// @brief Execute script in a new process
CGI::CGIProcess CGI::ExecuteCGIScript(const HTTPRequest& http_request)
{
  Path path_url{http_request.GetPath()};
  Path script{FindScript(path_url)};

  if (script.empty())
    return ScriptNotFound();

  CGIRequest cgi_request{ConstructRequest(http_request, script)};
  // TODO: cgi_request validation needed?

  CGIProcess process{ForkCGIProcess()};
  if (process.IsParent())
    return process;

  std::vector<char*> argv{ConvertToCstrVector(cgi_request.argv)};
  std::vector<char*> envp{ConvertToCstrVector(cgi_request.envp)};

  char* path{*argv.data()};
  execve(path, argv.data(), envp.data());

  process.socket.Reset();  // closing socket to sent EOF
  std::exit(EXIT_FAILURE);
  return ScriptUnableToRun();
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

CGI::CGIProcess CGI::ForkCGIProcess(void)
{
  Socket parent_socket, child_socket;
  try
  {
    std::tie(parent_socket, child_socket) = Socket::SocketPair(AF_UNIX, SOCK_STREAM, 0);
  }
  catch (const std::exception ex)
  {
    // Log L-0-L
    return ScriptUnableToRun();
  }

  CGIProcess process{};
  process.child_pid = fork();
  if (process.child_pid == -1)
    return ScriptUnableToRun();
  else if (process.child_pid == 0)
    process.socket = std::move(child_socket);
  else if (process.child_pid > 0)
    process.socket = std::move(parent_socket);
  return process;
}

// "cgi-bin/example-script"
// "cgi-bin/example-script/path/for/cgi"
// "cgi-bin/example-script/path/for/cgi?with=query&string=yo"
// "cgi-bin/example-script?query"

// cgi-bin/tools/http/script+path/for/cgi

// "cgi-bin"
// "cgi-bin/"
// "cgi-bin?query"

std::string TranslatePath(const Path& p) {}

CGI::CGIRequest CGI::ConstructRequest(const HTTPRequest& http_request, const Path& script)
{
  CGIRequest cgi_request{};

  cgi_request.envp.emplace_back("GATEWAY_INTERFACE=CGI/1.1");
  cgi_request.envp.emplace_back("SCRIPT_NAME=" + script.filename().u8string());
  cgi_request.envp.emplace_back("REQUEST_URI=" + std::string(http_request.GetTarget()));

  Path path_info{std::filesystem::relative(http_request.GetPath(), script)};
  if (!path_info.empty())
  {
    cgi_request.envp.emplace_back("PATH_INFO=" + path_info.u8string());
    // TODO: Should be DocumentRoot and not base_path_
    cgi_request.envp.emplace_back("PATH_TRANSLATED=" + (this->base_path_ / path_info).u8string());
  }

  const std::string_view query_string = http_request.GetQuery();
  if (!query_string.empty())
    cgi_request.envp.emplace_back("QUERY_STRING=" + std::string(query_string));
  else
    cgi_request.envp.emplace_back("QUERY_STRING=");

  const std::string& body = http_request.GetBody();
  if (!body.empty())
  {
    cgi_request.envp.emplace_back("CONTENT_LENGTH=" + std::to_string(body.length()));
    std::string_view content_type{http_request.GetHeader("content-type")};
    if (!content_type.empty())
      cgi_request.envp.emplace_back("CONTENT_TYPE=" + std::string(content_type));
  }

  return cgi_request;
}
