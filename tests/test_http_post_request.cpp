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

  route.allowedMask = RouteView::MethodMask::Post;

  HTTPRequest req;
  SetupPostRequest(req, "/new.txt", "hello");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 201);
  REQUIRE(fs::exists(base / "new.txt"));

  std::ifstream ifs(base / "new.txt", std::ios::binary);
  std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
  REQUIRE(content == "hello");
}

TEST_CASE("RequestHandler - POST / => 400", "[post][root]")
{
  const fs::path base = MakePostSandbox("post_root");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;

  HTTPRequest req;
  SetupPostRequest(req, "/", "data");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
}

TEST_CASE("RequestHandler - POST overwrites existing file => 204", "[post][fs]")
{
  const fs::path base = MakePostSandbox("overwrite");
  fs::create_directories(base);
  std::ofstream(base / "a.txt") << "old";

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;

  HTTPRequest req;
  SetupPostRequest(req, "/a.txt", "new");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 204);
  REQUIRE(res.GetBody().empty());

  std::ifstream ifs(base / "a.txt", std::ios::binary);
  std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
  REQUIRE(content == "new");
}

TEST_CASE("RequestHandler - POST with trailing slash => 400", "[post]")
{
  const fs::path base = MakePostSandbox("trailing slash");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;

  HTTPRequest req;
  SetupPostRequest(req, "/trailing.txt/", "/");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
}

TEST_CASE("RequestHandler - POST body too large => 413", "[post][limit]")
{
  const fs::path base = MakePostSandbox("too_large");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;
  route.clientMaxBody = 3;

  HTTPRequest req;
  SetupPostRequest(req, "/large.txt", "Dont expect me less than 3");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 413);
}

TEST_CASE("RequestHandler - POST into missing parent => 404", "[post][fs]")
{
  const fs::path base = MakePostSandbox("too_large");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;
  route.clientMaxBody = 3;

  HTTPRequest req;
  SetupPostRequest(req, "/large.txt", "Dont expect me less than 3");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 413);
}

TEST_CASE("RequestHandler - POST to existing directory => 400", "[post][fs]")
{
  const fs::path base = MakePostSandbox("post_to_dir");
  fs::create_directories(base / "dir");

  RouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;

  HTTPRequest req;
  SetupPostRequest(req, "/dir", "hi");

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
}

TEST_CASE("RequestHandler - POST with alias writes under alias base", "[post][alias]")
{
  const fs::path aliasBase = MakePostSandbox("alias_post");
  // aliasBase is where files should land

  HTTPRequest req;
  SetupPostRequest(req, "/static/x.txt", "hi");

  RouteView route;
  SetupRoute(route);
  route.alias = aliasBase;
  route.allowedMask = RouteView::MethodMask::Get | RouteView::MethodMask::Post;

  RequestHandler handler;

  HTTPResponse res = handler.HandleMethods(req, route, "/x.txt");  // remainder
  REQUIRE(res.GetStatusCode() == 201);
  REQUIRE(fs::exists(aliasBase / "x.txt"));
}
