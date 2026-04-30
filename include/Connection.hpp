/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Connection.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/03/17 11:33:36 by jboon         #+#    #+#                 */
/*   Updated: 2026/04/27 12:27:00 by jboon         ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONNECTION_H_
#define CONNECTION_H_

#include <deque>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "cgi/CGIProcess.hpp"
#include "cgi/CGIResponse.hpp"
#include "config/RouteView.hpp"
#include "config/ServerRegistry.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPValidator.hpp"
#include "http/SessionManager.hpp"
#include "io/Socket.hpp"
#include "router/Router.hpp"

class Connection
{
    using IpPort = ServerView::IpPort;

  public:
    Connection(Socket socket);
    Connection() = delete;
    Connection(const Connection& other) = delete;
    Connection(Connection&& other) noexcept = default;
    Connection& operator=(const Connection& rhs) = delete;
    Connection& operator=(Connection&& rhs) noexcept = default;
    ~Connection() = default;

    enum class State
    {
      kKeepAlive,
      kClose,
      kError
    };

    struct PendingResponse
    {
        enum class State
        {
          kWaiting,
          kReady
        };

        PendingResponse(State state, int cgiFd, std::string wire, bool closeAfter)
            : state_(state), cgiFd_(cgiFd), wire_(wire), closeAfter_(closeAfter), remaining_(wire.length())
        {
        }

        State state_;
        int cgiFd_;         // valid only for CGI-backed items
        std::string wire_;  // valid when ready
        bool closeAfter_;
        std::size_t remaining_;
    };

    using ConnectionResult = std::pair<Connection::State, std::vector<cgi::CGIProcess>>;

    const Socket& GetSocket(void) const;
    void SetPeerClosed(bool close);
    bool HasPendingOutput(void) const;
    bool HasPauseReading(void) const;
    void Clear(void);
    ConnectionResult HandleRequest(const IpPort& ipport, const Router& router, const ServerRegistry& serverRegistry,
                                   SessionManager& session_manager);
    State HandleResponse(void);
    void UpdateCgiResponse(const int cgiFd, const cgi::CGIResponse& cgiResponse);
    void UpdateCgiErrorResponse(const int cgiFd, const cgi::CGIRequest& cgiRequest, const Router& router,
                                const ServerRegistry& serverRegistry);
    std::optional<cgi::CGIProcess> RedirectCgiResponse(const int cgiFd, const std::string& localTarget,
                                                       const IpPort& ipPortServer, const std::string& hostname,
                                                       const Router& router, const ServerRegistry& serverRegistry);

  private:
    enum class ReadResult
    {
      kOk,
      kClosed,
      kFatal
    };

    ReadResult ReadOnce(std::string& out);
    void InitBodyParser(HTTPParser& parser, const HTTPRequest& request);
    std::optional<ValidationResult> HandleHeadersDone(const ServerRegistry& serverRegistry);
    bool CheckConnectionClose(const HTTPRequest& request, const HTTPResponse& response) const;
    void QueueResponse(const HTTPResponse& response, bool closeAfter);
    void QueueError(ValidationResult result);
    void QueueCgiResponse(const int cgiFd, bool closeAfter);
    ConnectionResult ProcessInput(std::string_view in, const Router& router, const ServerRegistry& serverRegistry,
                                  SessionManager& sessionManager);
    Connection::State FailRequest(ValidationResult error);
    std::optional<ValidationResult> ValidatePartialRequest(HTTPRequest& request);
    void MatchRouteAndApplyLimits(const ServerRegistry& serverRegistry, const HTTPRequest& request);
    std::optional<ValidationResult> ConfigureBodyStorage(HTTPRequest& request);
    std::optional<ValidationResult> AttachRequestCookies(HTTPRequest& request);

    Socket socket_;
    HTTPParser parser_;
    IpPort ipport_;
    const RouteView* matchedRoute_;
    std::string matchedHost_;

    std::deque<PendingResponse> outputQueue_;  // queued responses (pipeline)
    std::size_t remaining_ = 0;                // number of bytes already sent
    bool closeAfterSend_ = false;
    bool peerClosed_ = false;
    bool isFirstResponse_ = true;

#ifdef UNIT_TEST
  public:
    using TestIpPort = ServerView::IpPort;

    ConnectionResult TestProcessInput(std::string_view in, const Router& router, const ServerRegistry& serverRegistry,
                                      SessionManager& sessionManager)
    {
      return ProcessInput(in, router, serverRegistry, sessionManager);
    }

    void TestSetIpPort(const ServerView::IpPort& ipport)
    {
      ipport_ = ipport;
    }

    const std::deque<PendingResponse>& TestGetOutputQueue() const
    {
      return outputQueue_;
    }

    bool TestGetCloseAfterSend() const
    {
      return closeAfterSend_;
    }
#endif
};

#endif  // CONNECTION_H_
