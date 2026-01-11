/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   CGI.hpp                                            :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/01/06 14:56:14 by jboon         #+#    #+#                 */
/*   Updated: 2026/01/12 00:30:41 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGI_H_
#define CGI_H_

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "io/Socket.hpp"

class CGI
{
  public:
    CGI(void) = default;
    CGI(const CGI& other) = delete;
    CGI(CGI&& other) noexcept = delete;
    ~CGI(void) = default;

    CGI& operator=(const CGI& other) = delete;
    CGI& operator=(CGI&& other) noexcept = delete;

    struct CGIRequest
    {
        std::vector<char*> argv;
        std::vector<char*> envp;
        std::string body;
    };

    struct CGIResponse
    {
        // Headers
        // Body
    };

    struct CGIProcess
    {
        bool IsParent(void)
        {
          return (child_pid != 0);
        }

        pid_t child_pid;
        Socket socket;
        CGIResponse response;
    };

    // Call constructor, init object and set flag. Check flag afterwards...

    bool IsCGIRequest(std::string_view url);

    // Create socket pair, fork, have parent
    CGIProcess ExecuteCGIScript(const struct HTTPRequest& request, std::string_view url);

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

    bool CacheCGIScriptPaths(std::string_view directory);
    Path FindScript(const Path& url);

    CGIProcess ForkCGIProcess(void);
    CGIProcess ScriptNotFound(void);
    CGIProcess ScriptUnableToRun(void);

    CGIRequest ConstructRequest(const struct HTTPRequest& request, const Path& script);

    std::string dir_name_{"cgi-bin"};
    Path base_path_;
    CGIScriptPaths cgi_script_paths_;
};

#endif  // CGI_H_
