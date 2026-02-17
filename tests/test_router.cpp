#include <functional>

#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPStatus.hpp"
#include "http/ResponseFactory.hpp"
#include "router/Router.hpp"

TEST_CASE("Router - Dispatch => 302", "[router][Dispatch]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";
  RouteView notHere;
  notHere.locationPrefix = "/not-here";
  notHere.ret = RouteView::ReturnRule{302, "/"};

  r.SetRoutesForTest({notHere}, root);

  HTTPRequest req;
  req.SetMethod(HTTP::Method::GET);
  REQUIRE(req.SetTarget("/not-here"));
  req.SetComplete(true);

  HTTPResponse res = r.Dispatch(req);
  REQUIRE(res.GetStatusCode() == static_cast<std::uint16_t>(HTTP::Status::FOUND));
  REQUIRE(res.GetFirstHeaderValueOf("Location") == "/");
}

TEST_CASE("Router - Match longest prefix", "[router][MatchRoute]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";
  RouteView images;
  images.locationPrefix = "/images";
  RouteView imagesPrivate;
  imagesPrivate.locationPrefix = "/images/private";

  r.SetRoutesForTest({images, imagesPrivate}, root);

  REQUIRE(r.MatchRoute("/images/logo.png").locationPrefix == "/images");
  REQUIRE(r.MatchRoute("/images/private/x").locationPrefix == "/images/private");
  REQUIRE(r.MatchRoute("/imagesprivate/x").locationPrefix == "/");  // fail back to root /
}

TEST_CASE("Router - error_page behavior", "[router][error_page]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";
  root.errorPages[404] = "/err.html";

  r.SetRoutesForTest({}, root);

  r.SetDispatchHookForTest(
      [](const HTTPRequest& req, const RouteView&, std::string_view) -> HTTPResponse
      {
        if (req.GetPath() == "/missing")
          return HTTP::response::MakeError(HTTP::Status::NOT_FOUND);
        if (req.GetPath() == "/err.html")
          return HTTP::response::MakeText(HTTP::Status::OK, "ERRORPAGE", "text/plain");
        return HTTP::response::MakeText(HTTP::Status::OK, "OK", "text/plain");
      });

  SECTION("Internal error_page preserves original status with replaced body")
  {
    HTTPRequest req;
    req.SetMethod(HTTP::Method::GET);
    REQUIRE(req.SetTarget("/missing"));
    req.SetComplete(true);

    HTTPResponse res = r.Dispatch(req);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody() == "ERRORPAGE");
  }

  SECTION("No error_page mapping returns original response")
  {
    root.errorPages.clear();
    r.SetRoutesForTest({}, root);

    HTTPRequest req;
    req.SetMethod(HTTP::Method::GET);
    REQUIRE(req.SetTarget("/missing"));
    req.SetComplete(true);

    HTTPResponse res = r.Dispatch(req);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }

  SECTION("External error_page => 302 (not original 404)")
  {
    root.errorPages.clear();
    root.errorPages[404] = "https://example.com/404.html";
    r.SetRoutesForTest({}, root);

    HTTPRequest req;
    req.SetMethod(HTTP::Method::GET);
    REQUIRE(req.SetTarget("/missing"));
    req.SetComplete(true);

    HTTPResponse res = r.Dispatch(req);

    REQUIRE(static_cast<int>(res.GetStatusCode()) == 302);
    REQUIRE(res.GetFirstHeaderValueOf("Location") == "https://example.com/404.html");
  }

  SECTION("Scheme-relative error_page is not treated as external")
  {
    root.errorPages.clear();
    root.errorPages[404] = "//example.com/404.html";
    r.SetRoutesForTest({}, root);

    HTTPRequest req;
    req.SetMethod(HTTP::Method::GET);
    REQUIRE(req.SetTarget("/missing"));
    req.SetComplete(true);

    HTTPResponse res = r.Dispatch(req);

    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
  }
}
