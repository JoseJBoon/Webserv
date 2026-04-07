/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   main.cpp                                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/13 17:24:28 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/01 20:54:10 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <cassert>
#include <cstdlib>
#include <iostream>

#include "EpollManager.hpp"
#include "Logger.hpp"
#include "Server.hpp"
#include "config/ServerRegistry.hpp"
#include "config/ServerView.hpp"
#include "exception/FileDescriptorException.hpp"
#include "io/Socket.hpp"
#include "webserv.hpp"

static void ConstructServers(std::vector<Server>& servers, const ServerRegistry& serverRegistry)
{
  assert(serverRegistry.GetServerViewCount() > 0);
  servers.reserve(serverRegistry.GetServerViewCount());
  for (std::size_t i = 0; i < serverRegistry.GetServerViewCount(); ++i)
  {
    const ServerView& serverView = serverRegistry.GetServerView(i);
    assert(serverView.ipPort.ip.empty() == false);
    assert(serverView.ipPort.port.empty() == false);
    const std::string& ip = serverView.ipPort.ip;
    const std::string& port = serverView.ipPort.port;
    try
    {
      if (ip.find_first_of(':') != std::string::npos)
      {
        servers.emplace_back(serverView.ipPort, Socket::Type::kIPv6, serverRegistry);
      }
      else if (ip.find_first_of('.') != std::string::npos)
      {
        servers.emplace_back(serverView.ipPort, Socket::Type::kIPv4, serverRegistry);
      }
      else
      {
        Logger::Log(LogLevel::WARNING,
                      "(ﾉ☉ヮ⚆)ﾉ ⌒*:･ﾟ✧ Skipped server <{}:{}>/{}: Unknown configurations for constructing the server.",
                      ip, port, *serverView.hostNames.begin());
      }
    }
    catch (const FileDescriptorException& ex)
    {
      Logger::Log(LogLevel::ERROR, "(҂◡_◡) ᕤ Failure to construct the server <{}:{}>/{}: {}", ip,
                    port, *serverView.hostNames.begin(), ex.what());
    }
  }

  assert(serverRegistry.GetServerCount() > 0);
  servers.reserve(serverRegistry.GetServerCount());
  for (const auto& serverData : serverRegistry.GetServerViewMap())
  {
    assert(serverData.first.ip.empty() == false);
    assert(serverData.first.port.empty() == false);
    assert(serverData.second.size() > 0);
    const std::string& ip = serverData.first.ip;
    const std::string& port = serverData.first.port;
    for (const ServerView* serverView : serverData.second)
    {
      try
      {
        if (ip.find_first_of(':') != std::string::npos)
        {
          servers.emplace_back(serverView->ipPort, Socket::Type::kIPv6, serverRegistry);
        }
        else if (ip.find_first_of('.') != std::string::npos)
        {
          servers.emplace_back(serverView->ipPort, Socket::Type::kIPv4, serverRegistry);
        }
        else
        {
          Logger::Log(LogLevel::WARNING,
                      "(ﾉ☉ヮ⚆)ﾉ ⌒*:･ﾟ✧ Skipped server <{}:{}>/{}: Unknown configurations for constructing the server.",
                      ip, port, *serverView->hostNames.begin());
        }
      }
      catch (const FileDescriptorException& ex)
      {
        Logger::Log(LogLevel::ERROR, "(҂◡_◡) ᕤ Failure to construct the server <{}:{}>/{}: {}", ip,
                    port, *serverView->hostNames.begin(), ex.what());
      }
    }
  }
}

int main(int argc, char* argv[])
{
  if (argc < 2)
  {
    std::cerr << "Please provide path to config file. Valid input: `./webserv file.conf [--option]`"
              << "\n";
    return EXIT_FAILURE;
  }

  std::optional<ServerRegistry> serverRegistry = LoadConfigs(argc, argv);
  if (serverRegistry == std::nullopt)
  {
    return (EXIT_FAILURE);
  }

  Logger::Log(LogLevel::INFO, "Server registry successfully constructed!");
  try
  {
    Logger::Log(LogLevel::INFO, "Setting up signals...");
    setupSignals();

    Logger::Log(LogLevel::INFO, "Constructing the servers...");
    std::vector<Server> servers;
    ConstructServers(servers, *serverRegistry);

    Logger::Log(LogLevel::INFO, "Listening on the sockets and adding them to the poll manager...");
    EpollManager manager;
    for (auto& server : servers)
      server.RegisterFD(manager);

    Logger::Log(LogLevel::INFO, "(⌒ω⌒)ﾉ Webserv is now running!");
    manager.EventLoop();
  }
  catch (const std::exception& e)
  {
    Logger::Log(LogLevel::CRITICAL, "ヽ(°〇°)ﾉ Webserv crashed: {}!", e.what());
    return (1);
  }
  Logger::Log(LogLevel::INFO, "(´ ▽ ` )ﾉ Goodbye!");
  return (EXIT_SUCCESS);
}
