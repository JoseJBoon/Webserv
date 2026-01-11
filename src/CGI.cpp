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

#include <filesystem>
#include <string_view>
#include <system_error>

#include "io/Socket.hpp"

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
CGI::CGIProcess CGI::ExecuteCGIScript(const struct HTTPRequest& http_request, std::string_view url)
{
  Path path_url{url};
  Path script{FindScript(path_url)};
  if (script.empty() || !std::filesystem::exists(script))  // || permissions
    return ScriptNotFound();

  CGIRequest cgi_request{ConstructRequest(http_request, script)};
  // TODO: cgi_request validation needed?

  CGIProcess process{ForkCGIProcess()};
  if (process.IsParent())
    return process;

  char* path{*cgi_request.argv.data()};
  execve(path, cgi_request.argv.data(), cgi_request.envp.data());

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
  return script;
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
CGI::CGIRequest CGI::ConstructRequest(const struct HTTPRequest& request, const Path& script)
{
  return {};
}
