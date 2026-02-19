/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.hpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 14:56:14 by jboon         #+#    #+#                 */
/*   Updated: 2026/02/15 14:52:02 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGI_H_
#define CGI_H_

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_set>

#include "Expected.hpp"
#include "cgi/CGIError.hpp"
#include "cgi/CGIProcess.hpp"
#include "http/HTTPRequest.hpp"

namespace cgi
{
  class CGI
  {
    public:
      // TODO: allow dir_name_ init (or set it when caching the script paths)
      // TODO: dir_name_ is only checked at the url part (alias it?)
      CGI(void);
      CGI(std::filesystem::path root, std::string_view cgi_bin);
      CGI(const CGI& other) = default;
      CGI(CGI&& other) noexcept = default;
      ~CGI(void) = default;

      CGI& operator=(const CGI& other) = delete;
      CGI& operator=(CGI&& other) noexcept = delete;

      bool IsHandledByCGI(std::string_view url) const noexcept;
      Expected<CGIProcess, CGIErrorCode> ExecuteCGIScript(const HTTPRequest& http_request, std::string_view server_info,
                                                          std::string_view client_info);
      bool IsEnabled(void) const noexcept;
      bool HasError(void) const noexcept;

    private:
      struct PathHash
      {
          std::size_t operator()(const std::filesystem::path& p) const noexcept
          {
            return std::filesystem::hash_value(p);
          }
      };

      using Path = std::filesystem::path;
      using CGIScriptPaths = std::unordered_set<Path, PathHash>;

      bool CacheCGIScriptPaths(Path cgi_bin) noexcept;
      Path FindScript(const Path& url) noexcept;
      bool ValidateScriptState(const Path& script) noexcept;

      // std::string dir_name_{"./cgi-bin"};
      // Path absolute_path_;
      Path relative_path_;
      CGIScriptPaths cgi_script_paths_;
      bool is_valid;

#ifdef UNIT_TEST
    public:
      CGIScriptPaths& GetCgiScriptPaths(void)
      {
        return (cgi_script_paths_);
      }
#endif
  };
}  // namespace cgi
#endif  // CGI_H_
