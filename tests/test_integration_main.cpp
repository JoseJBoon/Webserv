#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

static std::string GetRequest(void)
{
  return "GET / HTTP/1.1\r\n"
         "Host: localhost\r\n"
         "Connection: close\r\n"
         "\r\n";
}

static std::string UnknownMethodRequest(void)
{
  return "UNKNOWN / HTTP/1.1\r\n"
         "Host: localhost\r\n"
         "Connection: close\r\n"
         "\r\n";
}

static std::string UnsupportedMethodRequest(void)
{
  return "PUT / HTTP/1.1\r\n"
         "Host: localhost\r\n"
         "Connection: close\r\n"
         "\r\n";
}

static std::string PostUploadRequest(const std::string& path, const std::string& body,
                                     const std::string& contentType = "text/plain")
{
  std::ostringstream oss;
  oss << "POST " << path << " HTTP/1.1\r\n"
      << "Host: localhost\r\n"
      << "Content-Type: " << contentType << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Connection: close\r\n"
      << "\r\n"
      << body;
  return oss.str();
}

static std::string PostDeclaredTooBig(const std::string& path, std::size_t declaredLen)
{
  std::ostringstream oss;
  oss << "POST " << path << " HTTP/1.1\r\n"
      << "Host: localhost\r\n"
      << "Content-Length: " << declaredLen << "\r\n"
      << "Connection: close\r\n"
      << "\r\n"
      << "x";
  return oss.str();
}

// static void rm_rf(const std::filesystem::path& p)
// {
//   std::error_code ec;
//   std::filesystem::remove_all(p, ec);
// }

static void fail(const std::string& msg, const std::string& resp = "")
{
  std::cerr << "FAIL: " << msg << "\n";
  if (!resp.empty())
  {
    std::cerr << "---- response ----\n" << resp << "\n------------------\n";
  }
  std::exit(1);
}

static pid_t spawn_server(const std::string& exe, const std::vector<std::string>& args)
{
  pid_t pid = ::fork();
  if (pid < 0)
    fail("fork failed");

  if (pid == 0)
  {
    std::vector<char*> av;
    av.reserve(args.size() + 2);
    av.push_back(const_cast<char*>(exe.c_str()));
    for (const std::string& arg : args)
      av.push_back(const_cast<char*>(arg.c_str()));
    av.push_back(nullptr);
    ::execv(exe.c_str(), av.data());
    std::perror("execv");
    std::_Exit(127);
  }
  return pid;
}

static void stop_server(pid_t pid)
{
  if (pid < 0)
    return;
  ::kill(pid, SIGTERM);
  int status{0};
  ::waitpid(pid, &status, 0);
}

static std::string read_file(const std::filesystem::path& p)
{
  std::ifstream in(p, std::ios::binary);
  std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  return s;
}

static void expect_file_equals(const std::filesystem::path& p, const std::string& want)
{
  if (!std::filesystem::exists(p))
    fail("uploaded file does not exist: " + p.string());

  std::string got = read_file(p);
  if (got != want)
    fail("uploaded file content mismatch: " + p.string());
}

static int connect_with_retry(const std::string& host, int port, int timeout)
{
  auto start = std::chrono::steady_clock::now();
  while (true)
  {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
      fail("socket failed");

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1)
      fail("inet_pton failed");
    if (::connect(fd, (sockaddr*)&addr, sizeof(addr)) == 0)
      return fd;
    ::close(fd);

    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start);
    if (static_cast<int>(elapsed.count()) > timeout)
      fail("server did not become ready in time");
  }
}

static std::string send_and_recv(const std::string& host, int port, const std::string& req)
{
  int fd = connect_with_retry(host, port, 2500);

  // ---- SEND ALL ----
  std::size_t total{0};
  while (total < req.size())
  {
    ssize_t sent = ::send(fd, req.data() + total, req.size() - total, 0);
    if (sent <= 0)
      fail("send failed");
    total += static_cast<std::size_t>(sent);
  }

  // ---- RECEIVE ALL ----
  std::string response;
  char buffer[4096];

  while (true)
  {
    ssize_t rec = ::recv(fd, buffer, sizeof(buffer), 0);
    if (rec == 0)
      break;
    if (rec < 0)
      fail("recv failed (connection reset/closed early?)", response);
    response.append(buffer, static_cast<std::size_t>(rec));
  }
  ::close(fd);
  return response;
}

static int parse_status_code(const std::string& resp)
{
  std::istringstream iss(resp);
  std::string httpver;
  int code = 0;
  iss >> httpver >> code;
  return code;
}

static void expect(const std::string& resp, const char* name, int allowed)
{
  int code = parse_status_code(resp);
  if (code == allowed)
    return;

  std::ostringstream oss;
  oss << name << ": unexpected status " << code;
  fail(oss.str(), resp);
}

//  c++ -std=c++17 -Wall -Wextra -Werror tests/test_integration_main.cpp -o integration_test

int main(int argc, char** argv)
{
  const std::string host = "127.0.0.1";
  int port = 8080;

  if (argc > 1)
  {
    port = std::stoi(argv[1]);
  }

  pid_t pid = spawn_server("./webserv", {std::to_string(port)});

  try
  {
    int fd = connect_with_retry(host, port, 2500);
    ::close(fd);

    {
      std::string resp = send_and_recv(host, port, GetRequest());
      expect(resp, "GET /", 200);
    }

    {
      std::string resp = send_and_recv(host, port, UnknownMethodRequest());
      expect(resp, "UNKNOWN method", 501);
    }

    {
      std::string resp = send_and_recv(host, port, UnsupportedMethodRequest());
      expect(resp, "PUT method", 501);
    }

    {
      const std::string body = "hello webserv\nline2\n";
      const std::string url = "/.upload_tmp/test.txt";

      std::string resp = send_and_recv(host, port, PostUploadRequest(url, body));
      expect(resp, "POST upload", 204);
      expect_file_equals("./www/.upload_tmp/test.txt", body);
    }

    {
      std::string resp = send_and_recv(host, port, PostDeclaredTooBig("/.upload_tmp/big.txt", (1u << 20) + 1));
      expect(resp, "POST too big", 413);
    }

    std::cerr << "OK: integration tests passed\n";
    stop_server(pid);
    return 0;
  }
  catch (...)
  {
    stop_server(pid);
    throw;
  }
}
