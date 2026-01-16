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
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "http/HTTPRequest.hpp"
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
        std::vector<std::string> argv;
        std::vector<std::string> envp;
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

        bool IsError(void)
        {
          return (child_pid == -1);
        }

        pid_t child_pid{-1};
        Socket socket;
        CGIResponse response;
    };

    // Call constructor, init object and set flag. Check flag afterwards...

    bool IsCGIRequest(std::string_view url);

    // Create socket pair, fork, have parent
    CGIProcess ExecuteCGIScript(const HTTPRequest& http_request, std::string_view server_info,
                                std::string_view client_info);

  private:
    struct PathHash
    {
        std::size_t operator()(const std::filesystem::path& p) const noexcept
        {
          return std::filesystem::hash_value(p);
        }
    };

    // https://www.cppstories.com/2021/heterogeneous-access-cpp20/
    // https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0919r3.html
    struct StringHash
    {
        using is_transparent = void;

        [[nodiscard]] std::size_t operator()(const char* cstr) const
        {
          return std::hash<std::string_view>{}(cstr);
        }

        [[nodiscard]] std::size_t operator()(std::string_view sv) const
        {
          return std::hash<std::string_view>{}(sv);
        }

        [[nodiscard]] std::size_t operator()(std::string& s) const
        {
          return std::hash<std::string>{}(s);
        }
    };

    using Path = std::filesystem::path;
    using CGIScriptPaths = std::unordered_set<Path, PathHash>;

    bool CacheCGIScriptPaths(std::string_view directory);
    Path FindScript(const Path& url);
    bool ValidateScriptState(const Path& script);

    CGIProcess ForkCGIProcess(void);
    CGIProcess ScriptNotFound(void);
    CGIProcess ScriptUnableToRun(void);

    CGIRequest ConstructRequest(const HTTPRequest& http_request, const Path& script, std::string_view server_info,
                                std::string_view client_info);

    std::string dir_name_{"cgi-bin"};
    Path base_path_;
    CGIScriptPaths cgi_script_paths_;
};

#endif  // CGI_H_
