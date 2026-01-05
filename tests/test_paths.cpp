#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"

TEST_CASE("Path normalization via request target", "[request][path]")
{
    HTTPRequest request;

    SECTION("Basic paths")
    {
        request.SetTarget("/");
        REQUIRE(request.GetPath() == "/");

        request.SetTarget("/test");
        REQUIRE(request.GetPath() == "/test");

        request.SetTarget("/test/foo");
        REQUIRE(request.GetPath() == "/test/foo");
    }

    SECTION("Dot segments")
    {
        request.SetTarget("/./test");
        REQUIRE(request.GetPath() == "/test");

        request.SetTarget("/test/./foo");
        REQUIRE(request.GetPath() == "/test/foo");

        request.SetTarget("/test/../foo");
        REQUIRE(request.GetPath() == "/foo");

        request.SetTarget("/../test");
        REQUIRE_FALSE(request.IsComplete()); // or validation fails
    }

    SECTION("Multiple slashes")
    {
        request.SetTarget("//test");
        REQUIRE(request.GetPath() == "/test");

        request.SetTarget("/test///foo");
        REQUIRE(request.GetPath() == "/test/foo");
    }

    SECTION("Trailing slashes")
    {
        request.SetTarget("/test/");
        REQUIRE(request.GetPath() == "/test/");

        request.SetTarget("/");
        REQUIRE(request.GetPath() == "/");
    }

    SECTION("Path traversal attempts")
    {
        request.SetTarget("/../etc/passwd");
        REQUIRE_FALSE(request.IsComplete());

        request.SetTarget("/foo/../../bar");
        REQUIRE_FALSE(request.IsComplete());
    }

    SECTION("Complex cases")
    {
        request.SetTarget("/././test");
        REQUIRE(request.GetPath() == "/test");

        request.SetTarget("/a/b/c/./../../d");
        REQUIRE(request.GetPath() == "/a/d");
    }

    SECTION("Edge cases")
    {
        request.SetTarget("");
        REQUIRE_FALSE(request.IsComplete());

        request.SetTarget("test");
        REQUIRE_FALSE(request.IsComplete());

        request.SetTarget("./test");
        REQUIRE_FALSE(request.IsComplete());

        request.SetTarget("../test");
        REQUIRE_FALSE(request.IsComplete());

        request.SetTarget("../../test");
        REQUIRE_FALSE(request.IsComplete());

        request.SetTarget("/../../../test");
        REQUIRE_FALSE(request.IsComplete());
    }
}
