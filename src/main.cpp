/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   main.cpp                                           :+:    :+:            */
/*                                                     +:+                    */
/*   By: bewong <bewong@student.codam.nl>             +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/13 17:24:28 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/08 19:58:12 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <cstdlib>

#include "Logger.hpp"
#include "Server.hpp"
#include "webserv.hpp"
#include "config/ServerRegistry.hpp"

#include <iostream>

int main(int argc, char* argv[])
{
  std::optional<ServerRegistry> serverRegistry = LoadConfigs(argc, argv);
  if (serverRegistry == std::nullopt)
  {
    return (EXIT_FAILURE);
  }
  std::cout << static_cast<const void*>(serverRegistry.value().GetServersData()) << "\n";
  try
  {
    setupSignals();

    EpollManager manager;
    Server server{"8080"};

    server.ListenAndRegister(manager, 5);

    Logger::Log(LogLevel::INFO, "(⌒ω⌒)ﾉ Webserv running!");
    manager.EventLoop();
  }
  catch (const std::exception& e)
  {
    Logger::Log(LogLevel::CRITICAL, "ヽ(°〇°)ﾉ Webserv crashed {}!", e.what());
    return (1);
  }
  Logger::Log(LogLevel::INFO, "(´ ▽ ` )ﾉ Goodbye!");
  return (EXIT_SUCCESS);
}
