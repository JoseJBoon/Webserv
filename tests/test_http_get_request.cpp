#include <filesystem>
#include <fstream>
#include <iostream>

#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "router/RequestHandler.hpp"
#include "router/Router.hpp"


namespace fs = std::filesystem;

static void EnsureAutoindexFixture()
{
  fs::remove_all("./tests/test_files/dir");
  fs::create_directories("./tests/test_files/dir/sub");
  std::ofstream("./tests/test_files/dir/a.txt") << "hello";
  // IMPORTANT: do not create ./tests/test_files/dir/index.html
}
static void SetupRoute(RouteView& route)
{
  route.root = "./tests/test_files";
  route.index = "index.html";
  route.autoindex = false;
}

static void SetupRequest(HTTPRequest& req, const std::string& target)
{
  req.SetMethod("GET");
  req.SetTarget(target);
  req.SetVersion("HTTP/1.1");
  req.AddHeader("Host", "localhost");
}

static void CreatePermissionDeniedFile(const fs::path& p)
{
  fs::create_directories(p.parent_path());
  {
    std::ofstream ofs(p);
    ofs << "secret";
  }
  fs::permissions(p, fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read, fs::perm_options::remove);
}

TEST_CASE("RequestHandler - GET / uses index without remainder", "[HandleGet]")
{
  HTTPRequest req;
  SetupRequest(req, "/");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());
  REQUIRE(res.GetStatusCode() == 200);
}

TEST_CASE("RequestHandler - GET non-existent file", "[InspectPath]")
{
  HTTPRequest req;
  SetupRequest(req, "/non_existent_file");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 404);
}

TEST_CASE("RequestHandler - GET permission denied file", "[ReadFile]")
{
  namespace fs = std::filesystem;

  const fs::path file = "./tests/test_files/permission_denied";
  CreatePermissionDeniedFile(file);

  HTTPRequest req;
  SetupRequest(req, "/permission_denied");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());
  REQUIRE(res.GetStatusCode() == 403);

  fs::permissions(file, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::add);
  fs::remove(file);
}

TEST_CASE("RequestHandler - GET directory without trailing slash redirects to slash", "[HandleGet]")
{
  HTTPRequest req;
  SetupRequest(req, "/dir");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 301);
  REQUIRE(res.GetFirstHeaderValueOf("Location") == "/dir/");
}

TEST_CASE("RequestHandler - GET directory with trailing slash", "[HandleDirectoryGet]")
{
  HTTPRequest req;
  SetupRequest(req, "/dir/");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 403);
}

TEST_CASE("RequestHandler - GET autoindex", "[HandleDirectoryGet]")
{
  HTTPRequest req;
  SetupRequest(req, "/dir/");

  RouteView route;
  SetupRoute(route);
  route.autoindex = true;

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 200);
}

TEST_CASE("RequestHandler - GET autoindex lists files and dirs", "[HandleDirectoryGet]")
{
  EnsureAutoindexFixture();

  HTTPRequest req;
  SetupRequest(req, "/dir/");

  RouteView route;
  SetupRoute(route);
  route.autoindex = true;

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 200);

  const std::string& body = res.GetBody();

//   std::cout << body << std::endl;
  REQUIRE(body.find("<title>Index of /dir/</title>") != std::string::npos);
  REQUIRE(body.find("<h1>Index of /dir/</h1>") != std::string::npos);

  REQUIRE(body.find("a.txt") != std::string::npos);
  REQUIRE(body.find("href='/dir/a.txt'") != std::string::npos);

  REQUIRE(body.find("sub/") != std::string::npos);
  REQUIRE(body.find("href='/dir/sub/'") != std::string::npos);
}

TEST_CASE("RequestHandler - Default route allows GET only - POST returns 405", "[HandleMethods]")
{
  std::filesystem::create_directories("./tests/test_files");
  std::ofstream("./tests/test_files/a.txt") << "hi";

  HTTPRequest req;
  SetupRequest(req, "/a.txt");
  req.SetMethod("POST");

  RouteView route;
  SetupRoute(route);  // sets root/index/autoindex
  route.root = "./tests/test_files";
  route.allowedMask = RouteView::M_GET;  // explicit default

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 405);
  REQUIRE(res.GetFirstHeaderValueOf("Allow") == "GET");
}

TEST_CASE("RequestHandler - allowed_methods enables POST - POST succeeds", "[HandleMethods]")
{
  std::filesystem::create_directories("./tests/test_files");
  std::ofstream("./tests/test_files/a.txt") << "hi";

  HTTPRequest req;
  SetupRequest(req, "/a.txt");
  req.SetMethod("POST");

  RouteView route;
  SetupRoute(route);
  route.root = "./tests/test_files";
  route.allowedMask = RouteView::M_GET | RouteView::M_POST;

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() != 405);  // or assert exact expected POST status
}

TEST_CASE("RequestHandler - Unsupported method returns 501", "[HandleMethods]")
{
  HTTPRequest req;
  SetupRequest(req, "/a.txt");
  req.SetMethod("PUT");

  RouteView route;
  SetupRoute(route);

  RequestHandler handler;
  HTTPResponse res = handler.HandleMethods(req, route, /*remainder=*/req.GetPath());

  REQUIRE(res.GetStatusCode() == 501);
}
