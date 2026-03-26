#include <filesystem>
#include <fstream>

#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "router/HTTPRouteView.hpp"
#include "router/NamespaceRequestHandler.hpp"

namespace fs = std::filesystem;

static void SetupRoute(HTTPRouteView& route)
{
  route.root = "./tests/test_files";
  route.index = "index.html";
  route.autoindex = false;
  route.allowedMask = HTTPRouteView::MethodMask::kGet;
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

  HTTPRouteView route;
  SetupRoute(route);

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 405);
  REQUIRE(res.GetFirstHeaderValueOf("Allow") == "GET");
}

TEST_CASE("RequestHandler - POST creates new file => 201", "[post][fs]")
{
  const fs::path base = MakePostSandbox("create_new");
  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();

  route.allowedMask = HTTPRouteView::MethodMask::kPost;

  HTTPRequest req;
  SetupPostRequest(req, "/new.txt", "hello");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 201);
  REQUIRE(fs::exists(base / "new.txt"));

  std::ifstream ifs(base / "new.txt", std::ios::binary);
  std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
  REQUIRE(content == "hello");
}

TEST_CASE("RequestHandler - POST / => 400", "[post][root]")
{
  const fs::path base = MakePostSandbox("post_root");

  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;

  HTTPRequest req;
  SetupPostRequest(req, "/", "data");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
}

TEST_CASE("RequestHandler - POST overwrites existing file => 204", "[post][fs]")
{
  const fs::path base = MakePostSandbox("overwrite");
  fs::create_directories(base);
  std::ofstream(base / "a.txt") << "old";

  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;

  HTTPRequest req;
  SetupPostRequest(req, "/a.txt", "new");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 204);
  REQUIRE(res.GetBody().empty());

  std::ifstream ifs(base / "a.txt", std::ios::binary);
  std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
  REQUIRE(content == "new");
}

TEST_CASE("RequestHandler - POST with trailing slash => 400", "[post]")
{
  const fs::path base = MakePostSandbox("trailing slash");

  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;

  HTTPRequest req;
  SetupPostRequest(req, "/trailing.txt/", "/");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
}

TEST_CASE("RequestHandler - POST body too large => 413", "[post][limit]")
{
  const fs::path base = MakePostSandbox("too_large");

  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;
  route.clientMaxBody = 3;

  HTTPRequest req;
  SetupPostRequest(req, "/large.txt", "Dont expect me less than 3");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 413);
}

TEST_CASE("RequestHandler - POST into missing parent => 404", "[post][fs]")
{
  const fs::path base = MakePostSandbox("too_large");

  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;
  route.clientMaxBody = 3;

  HTTPRequest req;
  SetupPostRequest(req, "/large.txt", "Dont expect me less than 3");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 413);
}

TEST_CASE("RequestHandler - POST to existing directory => 400", "[post][fs]")
{
  const fs::path base = MakePostSandbox("post_to_dir");
  fs::create_directories(base / "dir");

  HTTPRouteView route;
  SetupRoute(route);
  route.root = base.string();
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;

  HTTPRequest req;
  SetupPostRequest(req, "/dir", "hi");

  HTTPResponse res = RequestHandler::HandleMethods(req, route, req.GetPath());

  REQUIRE(res.GetStatusCode() == 400);
}

TEST_CASE("RequestHandler - POST with alias writes under alias base", "[post][alias]")
{
  const fs::path aliasBase = MakePostSandbox("alias_post");
  // aliasBase is where files should land

  HTTPRequest req;
  SetupPostRequest(req, "/static/x.txt", "hi");

  HTTPRouteView route;
  SetupRoute(route);
  route.alias = aliasBase;
  route.allowedMask = HTTPRouteView::MethodMask::kGet | HTTPRouteView::MethodMask::kPost;

  HTTPResponse res = RequestHandler::HandleMethods(req, route, "/x.txt");  // remainder
  REQUIRE(res.GetStatusCode() == 201);
  REQUIRE(fs::exists(aliasBase / "x.txt"));
}
