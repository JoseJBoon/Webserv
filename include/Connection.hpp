/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   Connection.hpp                                     :+:    :+:            */
/*                                                     +:+                    */
/*   By: jboon <jboon@student.codam.nl>               +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/03/17 11:33:36 by jboon         #+#    #+#                 */
/*   Updated: 2026/03/31 11:55:30 by bewong        ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONNECTION_H_
#define CONNECTION_H_

#include <deque>
#include <string>
#include <string_view>

#include "config/RouteView.hpp"
#include "http/HTTPParser.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/SessionManager.hpp"
#include "io/Socket.hpp"
#include "router/Router.hpp"

class Connection
{
  public:
    Connection(Socket socket);
    Connection(void) = delete;
    Connection(const Connection& other) = delete;
    Connection(Connection&& other) noexcept = default;
    Connection& operator=(const Connection& rhs) = delete;
    Connection& operator=(Connection&& rhs) noexcept = default;
    ~Connection(void) = default;

    enum class State
    {
      kKeepAlive,
      kClose,
      kError
    };

    const Socket& GetSocket(void) const;
    void SetPeerClosed(bool close);
    void Clear(void);
    State HandleRequest(SessionManager& session_manager);
    State HandleResponse(void);
    bool HasPendingOutput(void) const;
    bool WantsWrite(void) const;

  private:
    enum class ReadResult
    {
      kOk,
      kEmpty,
      kClosed,
      kFatal
    };

    ReadResult ReadOnce(std::string& out);
    void InitBodyParser(HTTPParser& parser, const HTTPRequest& req);
    bool HandleHeadersDone(void);
    bool CheckConnectionClose(const HTTPRequest* request, const HTTPResponse& response) const;
    HTTPResponse DispatchRequest(const HTTPRequest& req, const RouteView& route, const RouteView& serverRoute);
    void QueueResponse(const HTTPResponse& resp, bool closeAfter);
    void QueueError(ValidationResult result);

    State ProcessInput(std::string_view in, SessionManager& session_manager);

    Socket socket_;
    HTTPParser parser_;
    Router router_;

    std::deque<std::string> outputQueue_;  // queued responses (pipeline)
    std::size_t remaining_ = 0;            // number of bytes already sent
    bool closeAfterSend_ = false;
    bool peerClosed_ = false;
};

#endif  // CONNECTION_H_

