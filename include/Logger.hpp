/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Logger.hpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 10:16:48 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/14 15:34:58 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOGGER_H_
#define LOGGER_H_

#include <iostream>
#include <string>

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
