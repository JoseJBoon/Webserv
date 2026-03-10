#include <iostream>
#include <sstream>
#include <string>
#include <fstream>

#include "catch_amalgamated.hpp"
#include "config/Lexer.hpp"
#include "config/Parser.hpp"
#include "config/Validator.hpp"
#include "config/Builder.hpp"


TEST_CASE("empty input", "[Builder]")
{
  std::string raw = "\n"
                    "http {\n"
                    "  index indexHttp.html;\n"
                    "  autoindex on;\n"
                    "  client_max_body_size 10m;\n"
                    "  error_page 400 401 402 /http;\n"
                    "\n"
                    "  server {\n"
                    "    listen 8080;\n"
                    "    server_name example.com;\n"
                    "    client_max_body_size 2m;\n"
                    "    error_page 500 /server;\n"
                    "\n"
                    "    location / {\n"
                    "      root ./www;\n"
                    "      index indexLocation.html;\n"
                    "      autoindex off;\n"
                    "      error_page 504 /location;\n"
                    "    }\n"
                    "\n"
                    "    location /uploads {\n"
                    "      root ./www;\n"
                    "      client_max_body_size 10m;\n"
                    "      allowed_methods POST DELETE;\n"
                    "      error_page 400 401 402 /location;\n"
                    "    }\n"
                    "\n"
                    "    location /old-page {\n"
                    "      return 301 /new-page;\n"
                    "    }\n"
                    "\n"
                    "    location /cgi-bin {\n"
                    "      root ./www/cgi-bin;\n"
                    "      allowed_methods GET POST;\n"
                    "      cgi_extension php /usr/bin/php-cgi;\n"
                    "      cgi_extension py /usr/bin/python3;\n"
                    "    }\n"
                    "  }\n"
                    "}\n";

  std::stringstream buffer;
  auto* oldBuf = std::cerr.rdbuf(buffer.rdbuf());
  Lexer lexer;
  lexer.Lex(raw);
  Parser parser(lexer);
  parser.Parse();
  Validator validator(lexer, parser);
  validator.ValidateAst();
  Builder builder(parser);
  builder.Build();
  lexer.PrintErrorMessages();
  std::string output = buffer.str();std::cerr.rdbuf(oldBuf);

  REQUIRE(output.empty());
  REQUIRE(lexer.GetTokenError(0) == false);
  REQUIRE(lexer.GetTokenErrorMessage(0).empty() == true);
  REQUIRE(lexer.GetError() == false);
  REQUIRE(parser.GetError() == false);
  REQUIRE(validator.GetError() == false);

  REQUIRE(builder.GetServerCount() == 1);

  ServerView& serverView = builder.GetServerView(0);
  REQUIRE(serverView.hostNames[0] == "example.com");
  REQUIRE(serverView.ipPortList.size() == 1);
  REQUIRE(serverView.ipPortList.at("0.0.0.0") == static_cast<std::uint16_t>(8080));
  REQUIRE(serverView.routes.size() == 4);

  RouteView& routeView0 = serverView.routes[0];
  REQUIRE(routeView0.locationPrefix == "/");
  REQUIRE(routeView0.root == std::filesystem::path("./www"));
  REQUIRE(routeView0.alias.has_value() == false);
  REQUIRE(routeView0.index == "indexLocation.html");
  REQUIRE(routeView0.autoindex == false);
  REQUIRE(routeView0.clientMaxBody == std::size_t(2 * 1024 * 1024));
  REQUIRE(routeView0.allowedMask == RouteView::MethodMask::M_GET);
  REQUIRE(routeView0.ret.has_value() == false);
  REQUIRE(routeView0.errorPages.size() == 5);
  REQUIRE(routeView0.errorPages.at(400) == "/http");
  REQUIRE(routeView0.errorPages.at(401) == "/http");
  REQUIRE(routeView0.errorPages.at(402) == "/http");
  REQUIRE(routeView0.errorPages.at(500) == "/server");
  REQUIRE(routeView0.errorPages.at(504) == "/location");
  REQUIRE(routeView0.cgi == false);
  REQUIRE(routeView0.cgiExePaths.has_value() == false);

  RouteView& routeView1 = serverView.routes[1];
  REQUIRE(routeView1.locationPrefix == "/uploads");
  REQUIRE(routeView1.root == std::filesystem::path("./www"));
  REQUIRE(routeView1.alias.has_value() == false);
  REQUIRE(routeView1.index == "indexHttp.html");
  REQUIRE(routeView1.autoindex == true);
  REQUIRE(routeView1.clientMaxBody == std::size_t(10 * 1024 * 1024));
  REQUIRE(routeView1.allowedMask == (RouteView::MethodMask::M_POST | RouteView::MethodMask::M_DELETE));
  REQUIRE(routeView1.ret.has_value() == false);
  REQUIRE(routeView1.errorPages.size() == 4);
  REQUIRE(routeView1.errorPages.at(400) == "/location");
  REQUIRE(routeView1.errorPages.at(401) == "/location");
  REQUIRE(routeView1.errorPages.at(402) == "/location");
  REQUIRE(routeView1.errorPages.at(500) == "/server");
  REQUIRE(routeView1.cgi == false);
  REQUIRE(routeView1.cgiExePaths.has_value() == false);

  RouteView& routeView2 = serverView.routes[2];
  REQUIRE(routeView2.locationPrefix == "/old-page");
  REQUIRE(routeView2.root == std::filesystem::path("./www"));
  REQUIRE(routeView2.alias.has_value() == false);
  REQUIRE(routeView2.index == "indexHttp.html");
  REQUIRE(routeView2.autoindex == true);
  REQUIRE(routeView2.clientMaxBody == std::size_t(2 * 1024 * 1024));
  REQUIRE(routeView2.allowedMask == (RouteView::MethodMask::M_GET));
  REQUIRE(routeView2.ret.has_value() == true);
  REQUIRE(routeView2.ret->code == std::uint16_t(301));
  REQUIRE(routeView2.ret->target == "/new-page");
  REQUIRE(routeView2.errorPages.size() == 4);
  REQUIRE(routeView2.errorPages.at(400) == "/http");
  REQUIRE(routeView2.errorPages.at(401) == "/http");
  REQUIRE(routeView2.errorPages.at(402) == "/http");
  REQUIRE(routeView2.errorPages.at(500) == "/server");
  REQUIRE(routeView2.cgi == false);
  REQUIRE(routeView2.cgiExePaths.has_value() == false);

  RouteView& routeView3 = serverView.routes[3];
  REQUIRE(routeView3.locationPrefix == "/cgi-bin");
  REQUIRE(routeView3.root == std::filesystem::path("./www/cgi-bin"));
  REQUIRE(routeView3.alias.has_value() == false);
  REQUIRE(routeView3.index == "indexHttp.html");
  REQUIRE(routeView3.autoindex == true);
  REQUIRE(routeView3.clientMaxBody == std::size_t(2 * 1024 * 1024));
  REQUIRE(routeView3.allowedMask == (RouteView::MethodMask::M_GET | RouteView::MethodMask::M_POST));
  REQUIRE(routeView3.ret.has_value() == false);
  REQUIRE(routeView3.errorPages.size() == 4);
  REQUIRE(routeView3.errorPages.at(400) == "/http");
  REQUIRE(routeView3.errorPages.at(401) == "/http");
  REQUIRE(routeView3.errorPages.at(402) == "/http");
  REQUIRE(routeView3.errorPages.at(500) == "/server");
  REQUIRE(routeView3.cgi == false);
  REQUIRE(routeView3.cgiExePaths.has_value() == true);
  REQUIRE(routeView3.cgiExePaths->size() == 2);
  REQUIRE(routeView3.cgiExePaths->at("php") == std::filesystem::path("/usr/bin/php-cgi"));
  REQUIRE(routeView3.cgiExePaths->at("py") == std::filesystem::path("/usr/bin/python3"));
}