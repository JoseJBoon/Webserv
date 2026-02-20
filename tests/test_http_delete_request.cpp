#include <filesystem>
#include <fstream>

#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "router/RequestHandler.hpp"
#include "router/RouteView.hpp"

namespace fs = std::filesystem;

static void SetupRoute(RouteView& route)
{
  route.root = "./tests/test_files";
  route.index = "index.html";
  route.autoindex = false;
  route.allowedMask = RouteView::MethodMask::Get;
}

static void SetupDeleteRequest(HTTPRequest& req, const std::string& target)
{
  req.SetMethod("DELETE");
  req.SetTarget(target);
  req.SetVersion("HTTP/1.1");
  req.AddHeader("Host", "localhost");
}

static fs::path MakeDeleteSandbox(const char* name)
{
  const fs::path base = fs::path("./tests/test_files/delete_sandbox") / name;
  std::error_code ec;
  fs::remove_all(base, ec);
  fs::create_directories(base, ec);
  return base;
}

TEST_CASE("RequestHandler - DELETE not allowed => 405", "[delete][methods]")
{
  HTTPRequest req;
  SetupDeleteRequest(req, "/dir/a.txt");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 405);
  REQUIRE(res.GetFirstHeaderValueOf("Allow") == "GET");
}

TEST_CASE("RequestHandler - DELETE allowed => 204", "[delete][methods]")
{
  fs::path base = MakeDeleteSandbox("delete");
  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Delete;
  std::ofstream(base / "delete.txt") << "delete";
  REQUIRE(fs::exists(base / "delete.txt"));

  HTTPRequest req;
  SetupDeleteRequest(req, "/delete.txt");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 204);
  REQUIRE(!fs::exists(base / "delete.txt"));
}

TEST_CASE("RequestHandler - DELETE non-existent file", "[delete][non-existent]")
{
  HTTPRequest req;
  SetupDeleteRequest(req, "/non_existent_file");

  RouteView route;
  SetupRoute(route);
  route.allowedMask = RouteView::MethodMask::Delete;

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 404);
}

TEST_CASE("RequestHandler - DELETE with trailing slash => 400", "[delete][methods]")
{
  fs::path base = MakeDeleteSandbox("trailing slash");
  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Delete;
  std::ofstream(base / "slash.txt") << "delete";

  HTTPRequest req;
  SetupDeleteRequest(req, "/slash.txt/");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
  REQUIRE(!fs::exists(base / "delete.txt"));
}

TEST_CASE("RequestHandler - DELETE / => 403", "[delete][root]")
{
  const fs::path base = MakeDeleteSandbox("delete_root");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Delete;

  HTTPRequest req;
  SetupDeleteRequest(req, "/");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 403);
}

TEST_CASE("RequestHandler - DELETE directory => 403", "[delete][dir]")
{
  const fs::path base = MakeDeleteSandbox("delete_dir");
  fs::create_directories(base / "dir");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Delete;

  HTTPRequest req;
  SetupDeleteRequest(req, "/dir");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 403);
}

TEST_CASE("RequestHandler - DELETE path traversal => 403", "[delete][path-traversal]")
{
  const fs::path base = MakeDeleteSandbox("delete_dir");
  fs::create_directories(base / "dir");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Delete;

  HTTPRequest req;
  SetupDeleteRequest(req, "../../dir");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 403);
}
