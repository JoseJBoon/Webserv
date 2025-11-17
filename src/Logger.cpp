/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Logger.cpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 11:15:07 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/17 11:20:52 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include "Logger.hpp"

std::ostream Logger::out_{std::cout.rdbuf()};

void Logger::SetToStdout(void)
{
  Logger::out_.rdbuf(std::cout.rdbuf());
}

void Logger::LogFormat(std::string_view format)
{
  out_ << format;
}

std::string_view Logger::LevelToString(LogLevel level)
{
  switch (level)
  {
    case LogLevel::DEBUG:
      return LOG_DEBUG LOG_BOLD "DEBUG   " LOG_CLEAR;
    case LogLevel::INFO:
      return LOG_INFO LOG_BOLD "INFO    " LOG_CLEAR;
    case LogLevel::WARNING:
      return LOG_WARNING LOG_BOLD "WARNING " LOG_CLEAR;
    case LogLevel::ERROR:
      return LOG_ERROR LOG_BOLD "ERROR   " LOG_CLEAR;
    case LogLevel::CRITICAL:
      return LOG_CRITICAL LOG_BOLD "CRITICAL" LOG_CLEAR;
  }
  return "UNKNOWN";
}
