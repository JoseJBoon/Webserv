#include <functional>

#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"
#include "http/HTTPResponse.hpp"
#include "http/HTTPStatus.hpp"
#include "http/ResponseFactory.hpp"
#include "router/Router.hpp"

namespace
{

  HTTPRequest MakeGet(std::string_view target)
  {
    HTTPRequest req;
    req.SetMethod(HTTP::Method::kGet);
    REQUIRE(req.SetTarget(target));
    req.SetComplete(true);
    return req;
  }

}  // namespace

TEST_CASE("Router - MatchRoute longest prefix + boundary", "[router][match]")
{
  Router r;

  HTTPRouteView root;
  root.locationPrefix = "/";

  HTTPRouteView images;
  images.locationPrefix = "/images";

  HTTPRouteView priv;
  priv.locationPrefix = "/images/private";

  r.SetRoutesForTest({images, priv}, root);

  SECTION("Longest prefix wins")
  {
    REQUIRE(r.MatchRoute("/images/logo.png").locationPrefix == "/images");
    REQUIRE(r.MatchRoute("/images/private/x").locationPrefix == "/images/private");
  }

  SECTION("Boundary prevents false match")
  {
    REQUIRE(r.MatchRoute("/imagesprivate/x").locationPrefix == "/");
  }

  SECTION("Exact and slash forms match")
  {
    REQUIRE(r.MatchRoute("/images").locationPrefix == "/images");
    REQUIRE(r.MatchRoute("/images/").locationPrefix == "/images");
  }
}

TEST_CASE("Router - remainder behavior via DispatchHandler", "[router][remainder]")
{
  Router r;

  HTTPRouteView root;
  root.locationPrefix = "/";

  HTTPRouteView st;
  st.locationPrefix = "/static";

  r.SetRoutesForTest({st}, root);

  SECTION("When path equals locationPrefix, remainder becomes '/'")
  {
    r.SetDispatchHookForTest(
        [](const HTTPRequest&, const HTTPRouteView& route, std::string_view rem) -> HTTPResponse
        {
          REQUIRE(route.locationPrefix == "/static");
          REQUIRE(rem == "/");
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/static"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 200);
  }

  SECTION("Suffix remainder includes leading slash for non-root prefixes")
  {
    r.SetDispatchHookForTest(
        [](const HTTPRequest&, const HTTPRouteView& route, std::string_view rem) -> HTTPResponse
        {
          REQUIRE(route.locationPrefix == "/static");
          REQUIRE(rem == "/a/b");
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    (void)r.Dispatch(MakeGet("/static/a/b"));
  }

  SECTION("Root prefix '/' produces remainder without leading slash (current behavior)")
  {
    // Only root route exists
    r.SetRoutesForTest({}, root);

    r.SetDispatchHookForTest(
        [](const HTTPRequest&, const HTTPRouteView& route, std::string_view rem) -> HTTPResponse
        {
          REQUIRE(route.locationPrefix == "/");
          REQUIRE(rem == "static/a/b");  // because substr(1) drops the leading '/'
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    (void)r.Dispatch(MakeGet("/static/a/b"));
  }
}

TEST_CASE("Router - return rules", "[router][return]")
{
  Router r;

  HTTPRouteView root;
  root.locationPrefix = "/";

  SECTION("return 302 sets Location")
  {
    HTTPRouteView rr = root;
    rr.locationPrefix = "/not-here";
    rr.ret = HTTPRouteView::ReturnRule{302, "/"};

    r.SetRoutesForTest({rr}, root);

    HTTPResponse res = r.Dispatch(MakeGet("/not-here"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 302);
    REQUIRE(res.GetFirstHeaderValueOf("Location") == "/");
  }

  SECTION("return 3xx with empty target => 500")
  {
    HTTPRouteView rr = root;
    rr.locationPrefix = "/bad";
    rr.ret = HTTPRouteView::ReturnRule{302, ""};

    r.SetRoutesForTest({rr}, root);

    HTTPResponse res = r.Dispatch(MakeGet("/bad"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 500);
  }

  SECTION("return 404 uses MakeError body (not empty)")
  {
    HTTPRouteView rr = root;
    rr.locationPrefix = "/missing";
    rr.ret = HTTPRouteView::ReturnRule{404, ""};

    r.SetRoutesForTest({rr}, root);

    HTTPResponse res = r.Dispatch(MakeGet("/missing"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }
}

TEST_CASE("Router - error_page behavior", "[router][error_page]")
{
  Router r;

  HTTPRouteView root;
  root.locationPrefix = "/";
  root.errorPages[404] = "/err.html";
  r.SetRoutesForTest({}, root);

  // Default hook used by most sections
  r.SetDispatchHookForTest(
      [](const HTTPRequest& req, const HTTPRouteView&, std::string_view) -> HTTPResponse
      {
        if (req.GetPath() == "/missing")
          return HTTP::response::MakeError(HTTP::Status::kNotFound);
        if (req.GetPath() == "/err.html")
          return HTTP::response::MakeText(HTTP::Status::kOk, "ERRORPAGE", "text/plain");
        return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
      });

  SECTION("Internal error_page replaces body but preserves original status")
  {
    HTTPResponse res = r.Dispatch(MakeGet("/missing"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody() == "ERRORPAGE");
  }

  SECTION("If error page points to same path, do not loop")
  {
    root.errorPages.clear();
    root.errorPages[404] = "/missing";  // self-loop target
    r.SetRoutesForTest({}, root);

    HTTPResponse res = r.Dispatch(MakeGet("/missing"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }

  SECTION("If error page itself fails, keep original response")
  {
    root.errorPages.clear();
    root.errorPages[404] = "/missing_err.html";
    r.SetRoutesForTest({}, root);

    r.SetDispatchHookForTest(
        [](const HTTPRequest& req, const HTTPRouteView&, std::string_view) -> HTTPResponse
        {
          if (req.GetPath() == "/missing" || req.GetPath() == "/missing_err.html")
            return HTTP::response::MakeError(HTTP::Status::kNotFound);
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/missing"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }

  SECTION("External error_page redirects with 302 and Location")
  {
    root.errorPages.clear();
    root.errorPages[404] = "https://example.com/404.html";
    r.SetRoutesForTest({}, root);

    HTTPResponse res = r.Dispatch(MakeGet("/missing"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 302);
    REQUIRE(res.GetFirstHeaderValueOf("Location") == "https://example.com/404.html");
  }

  SECTION("error_page applies to return-generated errors too")
  {
    HTTPRouteView rr = root;
    rr.locationPrefix = "/ret404";
    rr.ret = HTTPRouteView::ReturnRule{404, ""};

    // root has errorPages[404] = /err.html
    root.errorPages.clear();
    root.errorPages[404] = "/err.html";

    r.SetRoutesForTest({rr}, root);

    // hook needs to serve /err.html
    r.SetDispatchHookForTest(
        [](const HTTPRequest& req, const HTTPRouteView&, std::string_view) -> HTTPResponse
        {
          if (req.GetPath() == "/err.html")
            return HTTP::response::MakeText(HTTP::Status::kOk, "ERRORPAGE", "text/plain");
          // If Router tries to dispatch /ret404 through hook, return shouldn't use hook anyway
          return HTTP::response::MakeText(HTTP::Status::kOk, "OK", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/ret404"));
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody() == "ERRORPAGE");
  }
}
