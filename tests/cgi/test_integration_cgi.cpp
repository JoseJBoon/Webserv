/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   test_integration_cgi.cpp                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/02/19 10:35:00 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/19 10:35:00 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <chrono>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#include "Logger.hpp"
#include "cgi/CGI.hpp"
#include "cgi/CGIProcess.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"

#define BUF_SIZE 1024

namespace FileSystem = std::filesystem;

enum ExitCode
{
  kSuccess = EXIT_SUCCESS,
  kFailure = EXIT_FAILURE,
  kFailedToInitCGI = 3,  // safe range is from 3-125
  kFailedToCreateHTTPRequest,
  kEmptyCGICache,
  kCGIScriptNotFound,
  kCGIScriptMissingPermission,
  kCGIForkFailure,
  kCGIRedirectionFailure,
  kCGIScriptFailureToExec,
  kCGISocketPairFailure,
  kCGIScriptTimeOut,
  kCGIInvalidResponse,
  kCGIChildProcessTimedOut,
};

// FailedToInit CGI
// FailedToRead from stdin (general error)
// FailedToCreateHTTPRequest
// NotHandledByCGI
// FailedToExecuteCGI
//  - Script Not Found
//  - Script Permissions
//  - Fork failure
//  - SocketPair failure
//  * As Child
//    - Dup Failure
//    - execve failure
// HandleProcess Failure
//  - Timed out
//  - General error during the event loop
//  - Response is invalid
//  - exit status of child process

class StopWatch
{
  public:
    void Start(std::chrono::milliseconds max_duration)
    {
      timed_out = false;
      max_duration_ = max_duration;
      start_ = std::chrono::high_resolution_clock::now();
    }

    bool Tick(void)
    {
      clock end = std::chrono::high_resolution_clock::now();
      timed_out = (end - start_) >= max_duration_;
      return !timed_out;
    }

    bool TimedOut(void) const noexcept
    {
      return timed_out;
    }

    using clock = std::chrono::time_point<std::chrono::system_clock>;
    using milliseconds = std::chrono::milliseconds;

  private:
    milliseconds max_duration_;
    clock start_;
    bool timed_out;
};

std::string GetRawRequest(void)
{
  char buffer[BUF_SIZE];
  std::string message;

  while (std::cin.good() && std::cin.get(buffer, BUF_SIZE, '\0'))
    message.append(buffer);
  return message;
}

std::optional<HTTPRequest> CreateHTTPRequest(std::string_view message)
{
  HTTPParser parser;

  auto result = parser.Parse(message);
  if (result == HTTPParser::ParseResult::Error || result == HTTPParser::ParseResult::NeedMoreData)
    return std::nullopt;

  const HTTPRequest& request = parser.GetRequest();
  if (parser.NeedsBodyDecision())
  {
    if (request.HasHeader("transfer-encoding"))
      parser.SetChunked();
    else if (request.GetContentLength())
      parser.SetContentLength(request.GetContentLength().value());
    else
      parser.SetNoBody();
    parser.Parse("");
  }

  if (parser.HasError())
    return std::nullopt;
  return request;
}

int HandleProcess(cgi::CGIProcess& process)
{
  using namespace std::chrono_literals;
  StopWatch stop_watch;

  stop_watch.Start(2000ms);
  while (/*stop_watch.Tick() && */ !process.IsError() && !process.IsCompleted())
  {
    process.Update();
    Logger::Log(LogLevel::LDEBUG, "Update!");
    std::this_thread::sleep_for(50ms);
  }

  if (stop_watch.TimedOut())
  {
    Logger::Log(LogLevel::LDEBUG, "Time out!");
    return ExitCode::kCGIScriptTimeOut;
  }

  if (process.IsError())
  {
    Logger::Log(LogLevel::LDEBUG, "General Failure");
    return ExitCode::kFailure;
  }

  if (!process.GetResponse().IsValid())
  {
    Logger::Log(LogLevel::LDEBUG, "Invalid Response");
    return ExitCode::kCGIInvalidResponse;
  }

  std::cout << process.GetResponse() << std::endl;
  return process.GetWaitStatus();
}

int main(void)
{
  // Read in the request
  std::string raw_request{GetRawRequest()};
  if (raw_request.empty() || std::cin.fail())
    return ExitCode::kFailure;

  // Initialize CGI
  cgi::CGI cgi{(FileSystem::current_path() / "tests/cgi-bin"), "cgi-bin"};
  if (cgi.HasError())
    return ExitCode::kFailedToInitCGI;

  if (cgi.GetCgiScriptPaths().empty())
    return ExitCode::kEmptyCGICache;

  // Parse the request
  auto http_request = CreateHTTPRequest(raw_request);
  if (!http_request.has_value())
    return ExitCode::kFailedToCreateHTTPRequest;

  // Start up the CGI process
  std::string_view server_info{"127.0.0.1:8080"};
  std::string_view client_info{"127.0.0.2:8080"};
  auto process = cgi.ExecuteCGIScript(http_request.value(), server_info, client_info);
  if (!process.HasValue())
    return ExitCode::kCGIScriptNotFound + (static_cast<int>(process.GetError()) - 1);

  // Process the cgi
  std::signal(SIGPIPE, SIG_IGN);
  return HandleProcess(process.GetValue());
}
