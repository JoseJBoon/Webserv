/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Logger.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 10:16:48 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/17 10:57:19 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOGGER_H_
#define LOGGER_H_

#include <iomanip>
#include <iostream>
#include <string>

#define LOG_BOLD "\033[1m"
#define LOG_CLEAR "\033[0m"
#define LOG_DEBUG "\033[38;5;139m"
#define LOG_INFO "\033[38;5;114m"
#define LOG_WARNING "\033[38;5;221m"
#define LOG_ERROR "\033[38;5;196m"
#define LOG_CRITICAL "\033[38;5;203m"

enum class LogLevel
{
  DEBUG,
  INFO,
  WARNING,
  ERROR,
  CRITICAL
};

class Logger
{
  public:
    static void SetToStdout(void);
    static void SetToFile(std::string_view file);

    template <typename... Args>
    static void Log(LogLevel level, std::string_view format, Args&&... args);
    static std::string_view LevelToString(LogLevel level);

  private:
    static std::ostream out_;

    static void LogFormat(std::string_view format);
    template <typename T, typename... Args>
    static void LogFormat(std::string_view format, T&& arg, Args&&... args);
};

#include "Logger.tpp"

#endif
