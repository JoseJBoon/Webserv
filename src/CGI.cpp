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
#include <unordered_set>

#include "http/HTTPRequest.hpp"
#include "http/HTTPTypes.hpp"
#include "io/Socket.hpp"
#include "string.hpp"
#include "webserv.hpp"

namespace
{
  std::string_view GetAddressSegment(std::string_view socket_info)
  {
    std::size_t port_delimiter{socket_info.find_last_of(':')};
    if (port_delimiter == std::string_view::npos)
      return socket_info;
    return socket_info.substr(0, port_delimiter);
  }

  std::string_view GetPortNumber(std::string_view socket_info)
  {
    std::size_t port_delimiter{socket_info.find_last_of(':')};
    if (port_delimiter == std::string_view::npos)
      return {"UNKNOWN"};
    return socket_info.substr(port_delimiter, socket_info.length() - port_delimiter);
  }
}  // namespace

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
CGI::CGIProcess CGI::ExecuteCGIScript(const HTTPRequest& http_request, std::string_view server_info,
                                      std::string_view client_info)
{
  Path path_url{http_request.GetPath()};
  Path script{FindScript(path_url)};

  if (script.empty())
    return ScriptNotFound();

  CGIRequest cgi_request{ConstructRequest(http_request, script, server_info, client_info)};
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

CGI::CGIRequest CGI::ConstructRequest(const HTTPRequest& http_request, const Path& script, std::string_view server_info,
                                      std::string_view client_info)
{
  CGIRequest cgi_request{};
  auto& envp = cgi_request.envp;

  envp.emplace_back("GATEWAY_INTERFACE=CGI/1.1");
  envp.emplace_back("SCRIPT_NAME=" + script.filename().u8string());
  // cgi_request.envp.emplace_back("REQUEST_URI=" + std::string(http_request.GetTarget()));

  Path path_info{std::filesystem::relative(http_request.GetPath(), script)};
  if (!path_info.empty())
  {
    envp.emplace_back("PATH_INFO=" + path_info.u8string());
    // TODO: Should be DocumentRoot and not base_path_
    envp.emplace_back("PATH_TRANSLATED=" + (this->base_path_ / path_info).u8string());
  }

  const std::string_view query_string = http_request.GetQuery();
  if (!query_string.empty())
    envp.emplace_back("QUERY_STRING=" + std::string(query_string));
  else
    envp.emplace_back("QUERY_STRING=");

  const std::string& body = http_request.GetBody();
  if (!body.empty())
  {
    envp.emplace_back("CONTENT_LENGTH=" + std::to_string(body.length()));
    std::string_view content_type{http_request.GetHeader("content-type")};
    if (!content_type.empty())
      envp.emplace_back("CONTENT_TYPE=" + std::string(content_type));
  }

  // Client
  envp.emplace_back("REMOTE_ADDR=" + std::string{GetAddressSegment(client_info)});
  // should be fully qualified domain name of the client, however I'm skipping this because it requires access to the
  // socket class REMOTE_HOST   = "" | hostname | hostnumber
  envp.emplace_back("REMOTE_HOST=" + std::string{GetAddressSegment(client_info)});

  envp.emplace_back("REQUEST_METHOD=" + std::string{http_request.GetMethodString()});

  // Server
  // TODO: SERVER_NAME should be hostname (set in configuration)
  // server-name = hostname | ipv4-address | ( "[" ipv6-address "]" )
  envp.emplace_back("SERVER_NAME=[" + std::string{GetAddressSegment(server_info)} + "]");
  envp.emplace_back("SERVER_PORT=" + std::string{GetPortNumber(server_info)});
  envp.emplace_back("SERVER_PROTOCOL=" + std::string{http_request.GetVersion()});
  // TODO: make a const or macro for SERVER_SOFTWARE
  envp.emplace_back("SERVER_SOFTWARE=webserv/0.1");

  std::unordered_set<std::string> filter = {"content-length",   "content-type",       "authorization",
                                            "www-authenticate", "proxy-authenticate", "proxy-authorization"};

  // HTTP
  std::string env_var;
  const HTTP::Headers& http_headers = http_request.Headers();
  for (auto& [header, value] : http_headers)
  {
    // TODO: Filter out authorization fields, connection and redundant (like content-length and content-type)
    env_var.reserve(header.length() + value.length() + 1);
    env_var.append("HTTP_").append(header);
    String::ToUpper(String::ReplaceOccurrence(env_var, '-', '_'));
    // TODO: Loop through the values and append them together separated by ','
    env_var.append("=").append(value);
    envp.emplace_back(std::move(env_var));
  }

  return cgi_request;
}
