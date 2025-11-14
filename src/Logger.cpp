/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Logger.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 11:15:07 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/14 14:47:42 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Logger.hpp"

std::ostream Logger::out_{std::cout.rdbuf()};

void Logger::SetToStdout(void) { Logger::out_.rdbuf(std::cout.rdbuf()); }

void Logger::LogFormat(std::string_view format) { out_ << format << std::endl; }

std::string_view Logger::LevelToString(LogLevel level)
{
  switch (level)
  {
    case LogLevel::DEBUG:
      return "DEBUG";
    case LogLevel::INFO:
      return "INFO";
    case LogLevel::WARNING:
      return "WARNING";
    case LogLevel::ERROR:
      return "ERROR";
    case LogLevel::CRITICAL:
      return "CRITICAL";
  }
  return "UNKNOWN";
}

// void Logger::SetToFile(std::string_view file) {}
