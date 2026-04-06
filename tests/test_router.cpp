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
    HTTPRequest request;
    request.SetMethod(HTTP::Method::kGet);
    REQUIRE(request.SetTarget(target));
    request.SetComplete(true);
    return request;
  }

}  // namespace

TEST_CASE("Router - remainder behavior via DispatchHandler", "[router][remainder]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";

  RouteView st;
  st.locationPrefix = "/static";

  SECTION("When path equals locationPrefix, remainder becomes '/'")
  {
    r.SetDispatchHookForTest(
        [](const HTTPRequest&, const RouteView& route, std::string_view rem) -> HTTPResponse
        {
          REQUIRE(route.locationPrefix == "/static");
          REQUIRE(rem == "/");
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/static"), st);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 200);
  }

  SECTION("Suffix remainder includes leading slash for non-root prefixes")
  {
    r.SetDispatchHookForTest(
        [](const HTTPRequest&, const RouteView& route, std::string_view rem) -> HTTPResponse
        {
          REQUIRE(route.locationPrefix == "/static");
          REQUIRE(rem == "/a/b");
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    (void)r.Dispatch(MakeGet("/static/a/b"), st);
  }

  SECTION("Root prefix '/' produces remainder without leading slash (current behavior)")
  {
    r.SetDispatchHookForTest(
        [](const HTTPRequest&, const RouteView& route, std::string_view rem) -> HTTPResponse
        {
          REQUIRE(route.locationPrefix == "/");
          REQUIRE(rem == "static/a/b");
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    (void)r.Dispatch(MakeGet("/static/a/b"), root);
  }
}

TEST_CASE("Router - return rules", "[router][return]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";

  SECTION("return 302 sets Location")
  {
    RouteView rr = root;
    rr.locationPrefix = "/not-here";
    rr.returnRule = RouteView::ReturnRule{302, "/"};

    HTTPResponse res = r.Dispatch(MakeGet("/not-here"), rr);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 302);
    REQUIRE(res.GetFirstHeaderValueOf("Location") == "/");
  }

  SECTION("return 3xx with empty target => 302")
  {
    RouteView rr = root;
    rr.locationPrefix = "/bad";
    rr.returnRule = RouteView::ReturnRule{302, ""};

    HTTPResponse res = r.Dispatch(MakeGet("/bad"), rr);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 302);
  }

  SECTION("return 404 uses MakeError body (not empty)")
  {
    RouteView rr = root;
    rr.locationPrefix = "/missing";
    rr.returnRule = RouteView::ReturnRule{404, ""};

    HTTPResponse res = r.Dispatch(MakeGet("/missing"), rr);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }
}

TEST_CASE("Router - error_page behavior", "[router][error_page]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";

  SECTION("Internal error_page replaces body but preserves original status")
  {
    root.errorPages.clear();
    root.errorPages[404] = "/err.html";

    r.SetDispatchHookForTest(
        [](const HTTPRequest& request, const RouteView&, std::string_view) -> HTTPResponse
        {
          if (request.GetPath() == "/missing")
            return HTTP::response::MakeError(HTTP::Status::kNotFound);
          if (request.GetPath() == "/err.html")
            return HTTP::response::MakeText(HTTP::Status::kOk, "ERRORPAGE", "text/plain");
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/missing"), root);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody() == "ERRORPAGE");
  }

  SECTION("If error page points to same path, do not loop")
  {
    root.errorPages.clear();
    root.errorPages[404] = "/missing";

    r.SetDispatchHookForTest(
        [](const HTTPRequest& request, const RouteView&, std::string_view) -> HTTPResponse
        {
          if (request.GetPath() == "/missing")
            return HTTP::response::MakeError(HTTP::Status::kNotFound);
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/missing"), root);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }

  SECTION("If error page itself fails, keep original response")
  {
    root.errorPages.clear();
    root.errorPages[404] = "/missing_err.html";

    r.SetDispatchHookForTest(
        [](const HTTPRequest& request, const RouteView&, std::string_view) -> HTTPResponse
        {
          if (request.GetPath() == "/missing" || request.GetPath() == "/missing_err.html")
            return HTTP::response::MakeError(HTTP::Status::kNotFound);
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/missing"), root);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody().find("Not Found") != std::string::npos);
  }

  SECTION("External error_page redirects with 302 and Location")
  {
    root.errorPages.clear();
    root.errorPages[404] = "https://example.com/404.html";

    r.SetDispatchHookForTest(
        [](const HTTPRequest& request, const RouteView&, std::string_view) -> HTTPResponse
        {
          if (request.GetPath() == "/missing")
            return HTTP::response::MakeError(HTTP::Status::kNotFound);
          return HTTP::response::MakeText(HTTP::Status::kOk, "kOk", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/missing"), root);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 302);
    REQUIRE(res.GetFirstHeaderValueOf("Location") == "https://example.com/404.html");
  }

  SECTION("error_page applies to return-generated errors too")
  {
    RouteView rr;
    rr.locationPrefix = "/ret404";
    rr.returnRule = RouteView::ReturnRule{404, ""};
    rr.errorPages.clear();
    rr.errorPages[404] = "/err.html";

    r.SetDispatchHookForTest(
        [](const HTTPRequest& request, const RouteView&, std::string_view) -> HTTPResponse
        {
          if (request.GetPath() == "/err.html")
            return HTTP::response::MakeText(HTTP::Status::kOk, "ERRORPAGE", "text/plain");
          return HTTP::response::MakeText(HTTP::Status::kOk, "OK", "text/plain");
        });

    HTTPResponse res = r.Dispatch(MakeGet("/ret404"), rr);
    REQUIRE(static_cast<int>(res.GetStatusCode()) == 404);
    REQUIRE(res.GetBody() == "ERRORPAGE");
  }
}

TEST_CASE("Router - longest prefix wins", "[router][match]")
{
  Router r;

  RouteView root;
  root.locationPrefix = "/";

  RouteView a;
  a.locationPrefix = "/static";

  RouteView b;
  b.locationPrefix = "/static/images";

  r.SetDispatchHookForTest(
      [](const HTTPRequest&, const RouteView& route, std::string_view) -> HTTPResponse
      {
        REQUIRE(route.locationPrefix == "/static/images");
        return HTTP::response::MakeText(HTTP::Status::kOk, "ok", "text/plain");
      });

  HTTPRequest request;
  request.SetMethod("GET");
  REQUIRE(request.SetTarget("/static/images/logo.png"));
  request.SetComplete(true);

  HTTPResponse res = r.Dispatch(request, b);

  REQUIRE(static_cast<int>(res.GetStatusCode()) == 200);
}
