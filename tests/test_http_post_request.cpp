#include <filesystem>
#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "router/RequestHandler.hpp"
#include "router/RouteView.hpp"
#include "router/Router.hpp"

namespace fs = std::filesystem;

static void SetupRoute(RouteView& route)
{
  route.root = "./tests/test_files";
  route.index = "index.html";
  route.autoindex = false;
  route.allowedMask = RouteView::M_GET;
}

static void SetupPostRequest(HTTPRequest& req, const std::string& target, std::string body)
{
  req.SetMethod("POST");
  req.SetTarget(target);
  req.SetVersion("HTTP/1.1");
  req.AddHeader("Host", "localhost");
  req.SetBody(std::move(body));
}

static fs::path MakePostSandbox(const char* name)
{
  const fs::path base = fs::path("./tests/test_files/post_sandbox") / name;
  std::error_code ec;
  fs::remove_all(base, ec);
  fs::create_directories(base, ec);
  return base;
}

TEST_CASE("RequestHandler - POST not allowed returns 405", "[post][methods]")
{
  HTTPRequest req;
  SetupPostRequest(req, "/a.txt", "hi");

  RouteView route;
  SetupRoute(route);
  route.allowedMask = RouteView::M_GET;  // default GET-only

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 405);
  REQUIRE(res.GetFirstHeaderValueOf("Allow") == "GET");
}

TEST_CASE("RequestHandler - POST creates new file => 201", "[post][fs]")
{
  const fs::path base = MakePostSandbox("create_new");
  RouteView route;
  SetupRoute(route);
  route.root = base.string();

  route.allowedMask = RouteView::M_POST;

  HTTPRequest req;
  SetupPostRequest(req, "/new.txt", "hello");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 201);
  REQUIRE(fs::exists(base / "new.txt"));
}
