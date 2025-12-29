#include "catch_amalgamated.hpp"
#include "http/HTTPRequest.hpp"

TEST_CASE("Path normalization", "[normalize_path]")
{
    HTTPRequest request;
    std::string result;

    SECTION("Basic paths")
    {
        REQUIRE(request.NormalizePath("/", result) == true);
        REQUIRE(result == "/");
        REQUIRE(request.NormalizePath("/test", result) == true);
        REQUIRE(result == "/test");
        REQUIRE(request.NormalizePath("/test/foo", result) == true);
        REQUIRE(result == "/test/foo");
    }

    SECTION("Dot segments")
    {
        REQUIRE(request.NormalizePath("/./test", result) == true);
        REQUIRE(result == "/test");
        REQUIRE(request.NormalizePath("/test/./foo", result) == true);
        REQUIRE(result == "/test/foo");
        REQUIRE(request.NormalizePath("/test/../foo", result) == true);
        REQUIRE(result == "/foo");
        REQUIRE(request.NormalizePath("/../test", result) == false);
    }

    SECTION("Multiple slashes")
    {
        REQUIRE(request.NormalizePath("//test", result) == true);
        REQUIRE(result == "/test");
        REQUIRE(request.NormalizePath("/test///foo", result) == true);
        REQUIRE(result == "/test/foo");
    }

    SECTION("Trailing slashes")
    {
        REQUIRE(request.NormalizePath("/test/", result) == true);
        REQUIRE(result == "/test/");
        REQUIRE(request.NormalizePath("/", result) == true);
        REQUIRE(result == "/");
    }

    SECTION("Path traversal attempts")
    {
        REQUIRE(request.NormalizePath("/../etc/passwd", result) == false);
        REQUIRE(request.NormalizePath("/foo/../../bar", result) == false);
    }

    SECTION("Complex cases")
    {
        REQUIRE(request.NormalizePath("/././test", result) == true);
        REQUIRE(result == "/test");
        REQUIRE(request.NormalizePath("/a/b/c/./../../d", result) == true);
        REQUIRE(result == "/a/d");
    }

    SECTION("Edge cases")
    {
        REQUIRE(request.NormalizePath("", result) == false);
        REQUIRE(request.NormalizePath("test", result) == false);
        REQUIRE(request.NormalizePath("./test", result) == false);
        REQUIRE(request.NormalizePath("../test", result) == false);
        REQUIRE(request.NormalizePath("../../test", result) == false);
        REQUIRE(request.NormalizePath("/../../../test", result) == false);
    }
}
