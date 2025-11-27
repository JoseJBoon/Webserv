#include <iostream>
#include <sstream>

#include "Logger.hpp"
#include "catch_amalgamated.hpp"

using namespace Catch::Matchers;

struct LogTest
{
    LogLevel level;
    std::string level_msg;

    LogTest(LogLevel level_, std::string level_msg_) : level(level_), level_msg(level_msg_) {}
};

/// @brief Test to check if the Logger will log the correct LogLevel tag and the basic message.
TEST_CASE("LogLevels", "[Logger]")
{
  std::ostringstream os;
  std::ostream org_cout{Logger::OverrideCoutBuf(os)};
  std::ostream org_cerr{Logger::OverrideCerrBuf(os)};

  auto log_test = GENERATE(LogTest(LogLevel::NONE, "UNKNOWN"), LogTest(LogLevel::LDEBUG, "DEBUG"),
                           LogTest(LogLevel::INFO, "INFO"), LogTest(LogLevel::WARNING, "WARNING"),
                           LogTest(LogLevel::ERROR, "ERROR"), LogTest(LogLevel::CRITICAL, "CRITICAL"),
                           LogTest(LogLevel::STDOUT, "UNKNOWN"), LogTest(LogLevel::STDERR, "UNKNOWN"));

  SECTION(log_test.level_msg)
  {
    Logger::Log(log_test.level, "this is log message!");
    CAPTURE(log_test.level, log_test.level_msg);
    REQUIRE_THAT(os.str(), ContainsSubstring(log_test.level_msg, Catch::CaseSensitive::Yes));
    REQUIRE_THAT(os.str(), ContainsSubstring("this is log message!", Catch::CaseSensitive::Yes));
  }

  os.str("");
  Logger::OverrideCoutBuf(org_cout);
  Logger::OverrideCerrBuf(org_cerr);
}

///@brief Test the Logger that it will output to the correct std output based on the LogLevel
TEST_CASE("std output or std error based on LogLevel", "[Logger]")
{
  std::ostringstream os_cout;
  std::ostringstream os_cerr;

  std::ostream org_cout{Logger::OverrideCoutBuf(os_cout)};
  std::ostream org_cerr{Logger::OverrideCerrBuf(os_cerr)};

  SECTION("Output to cout")
  {
    auto log_test = GENERATE(LogTest(LogLevel::NONE, "UNKNOWN"), LogTest(LogLevel::INFO, "INFO"),
                             LogTest(LogLevel::WARNING, "WARNING"), LogTest(LogLevel::STDOUT, "UNKNOWN"));
    Logger::Log(log_test.level, "this is log message!");
    INFO("Should print to cout");
    CAPTURE(log_test.level, log_test.level_msg);
    CHECK(os_cerr.str().length() == 0);
    REQUIRE(os_cout.str().length() > 0);
  }

  SECTION("Output to cerr")
  {
    auto log_test = GENERATE(LogTest(LogLevel::LDEBUG, "DEBUG"), LogTest(LogLevel::ERROR, "ERROR"),
                             LogTest(LogLevel::CRITICAL, "CRITICAL"), LogTest(LogLevel::STDERR, "UNKNOWN"));
    Logger::Log(log_test.level, "this is log message!");
    INFO("Should print to cerr");
    CAPTURE(log_test.level, log_test.level_msg);
    CHECK(os_cout.str().length() == 0);
    REQUIRE(os_cerr.str().length() > 0);
  }

  os_cout.str("");
  os_cerr.str("");
  Logger::OverrideCoutBuf(org_cout);
  Logger::OverrideCerrBuf(org_cerr);
}

///@brief test case for testing the logger to print out the correct amount of arguments per level
TEST_CASE("Log arguments", "[logger]")
{
  using is_case_sensitive = Catch::CaseSensitive;

  std::ostringstream os;

  std::ostream org_cout{Logger::OverrideCoutBuf(os)};
  std::ostream org_cerr{Logger::OverrideCerrBuf(os)};

  auto log_test = GENERATE(LogTest(LogLevel::NONE, "UNKNOWN"), LogTest(LogLevel::LDEBUG, "DEBUG"),
                           LogTest(LogLevel::INFO, "INFO"), LogTest(LogLevel::WARNING, "WARNING"),
                           LogTest(LogLevel::ERROR, "ERROR"), LogTest(LogLevel::CRITICAL, "CRITICAL"),
                           LogTest(LogLevel::STDOUT, "UNKNOWN"), LogTest(LogLevel::STDERR, "UNKNOWN"));

  SECTION("Amount of arguments matches the amount of format specifiers")
  {
    Logger::Log(log_test.level, "Hello, {}!", "world");
    REQUIRE_THAT(os.str(), EndsWith("Hello, world!\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "{}", "test this amazing string!! woot woot!");
    REQUIRE_THAT(os.str(), EndsWith("test this amazing string!! woot woot!\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "{}{}", "Hello,", " world!");
    REQUIRE_THAT(os.str(), EndsWith("Hello, world!\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "{}     maybe,   what is this {} random{}{} {}", "test", 42, 4, 2, "number");
    REQUIRE_THAT(os.str(), EndsWith("test     maybe,   what is this 42 random42 number\n", is_case_sensitive::Yes));
    os.str("");
  }

  SECTION("Amount of arguments that doesn't match the amount of format specifiers")
  {
    Logger::Log(log_test.level, "Hello, {}!", "world", 42);
    REQUIRE_THAT(os.str(), EndsWith("Hello, world!\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "What {} does {} mean to {}?", "|");
    REQUIRE_THAT(os.str(), EndsWith("What | does {} mean to {}?\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}", 'a', 'z', 42, "hello", ", ", "world");
    REQUIRE_THAT(os.str(), EndsWith("az42hello, world{}{}{}{}{}{}{}{}{}{}{}{}{}{}{}\n", is_case_sensitive::Yes));
    os.str("");
  }

  SECTION("No arguments with one or more format specifiers")
  {
    Logger::Log(log_test.level, "{}");
    REQUIRE_THAT(os.str(), EndsWith("{}\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "some {} text {}{} with format{} specifiers{} in {}between");
    REQUIRE_THAT(os.str(),
                 EndsWith("some {} text {}{} with format{} specifiers{} in {}between\n", is_case_sensitive::Yes));
    os.str("");

    Logger::Log(log_test.level, "{}{}{}{}{}{}{}{}{}{}{}{}{}");
    REQUIRE_THAT(os.str(), EndsWith("{}{}{}{}{}{}{}{}{}{}{}{}{}\n", is_case_sensitive::Yes));
    os.str("");
  }

  os.str("");
  Logger::OverrideCoutBuf(org_cout);
  Logger::OverrideCerrBuf(org_cerr);
}

///@brief Testcase with unclosed format specifiers ({})
TEST_CASE("Incomplete format specifier", "[logger]")
{
  std::ostringstream os;
  std::ostream org_cout{Logger::OverrideCoutBuf(os)};

  SECTION("Open or Closing specifier")
  {
    Logger::Log(LogLevel::INFO, "{", "My argument");
    REQUIRE_THAT(os.str(), EndsWith("{\n"));
    os.str("");

    Logger::Log(LogLevel::INFO, "{{", "My argument");
    REQUIRE_THAT(os.str(), EndsWith("{{\n"));
    os.str("");

    Logger::Log(LogLevel::INFO, "{{{{{{}", "My argument");
    REQUIRE_THAT(os.str(), EndsWith("{{{{{My argument\n"));
    os.str("");

    Logger::Log(LogLevel::INFO, "}", "My argument");
    REQUIRE_THAT(os.str(), EndsWith("}\n"));
    os.str("");

    Logger::Log(LogLevel::INFO, "{}}}}}}}}}}}", "My argument");
    REQUIRE_THAT(os.str(), EndsWith("My argument}}}}}}}}}}\n"));
    os.str("");
  }

  os.str("");
  Logger::OverrideCoutBuf(org_cout);
}
