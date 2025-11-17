/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Logger.tpp                                         :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2025/11/14 10:43:47 by jboon         #+#    #+#                 */
/*   Updated: 2025/11/17 11:21:40 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#include <chrono>
#include <ctime>
#include <utility>

template <typename T, typename... Args>
void Logger::LogFormat(std::string_view format, T&& arg, Args&&... args)
{
  std::size_t pos = format.find("{}");
  if (pos == std::string::npos)
    return (LogFormat(format));

  out_ << format.substr(0, pos) << std::forward<T>(arg);
  LogFormat(format.substr(pos + 2), std::forward<Args>(args)...);
}

template <typename... Args>
void Logger::Log(LogLevel level, std::string_view format, Args&&... args)
{
  using sclock = std::chrono::system_clock;

  auto now = sclock::now();
  const std::time_t time = sclock::to_time_t(now);
  std::tm tm;
  localtime_r(&time, &tm);

  LogFormat("[{}] {}: ", std::put_time(&tm, "%Y-%m-%d %H:%M:%S"), LevelToString(level));
  if (level == LogLevel::DEBUG)
    LogFormat("{} ({}): ", __FILE__, __LINE__);
  LogFormat(format, std::forward<Args>(args)...);
  out_ << std::endl;
}
