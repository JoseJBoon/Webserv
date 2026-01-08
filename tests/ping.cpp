#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "Client.hpp"
#include "Logger.hpp"

int main(int argc, char* argv[])
{
  using namespace std::chrono_literals;

  if (argc != 3)
  {
    std::cerr << "Usage: " << argv[0] << " <host> <port>\n";
    return 1;
  }

  Client client;

  try
  {
    client.Connect(argv[1], argv[2]);
    Logger::Log(LogLevel::INFO, "Client: connected to {}:{}", argv[1], argv[2]);
  }
  catch (const std::exception& e)
  {
    Logger::Log(LogLevel::ERROR, "Connect failed: {}", e.what());
    return 1;
  }

  std::cout << "\n=== HTTP test client ===\n";
  std::cout << "Paste an HTTP request.\n";
  std::cout << "End input with an empty line, or type \\send on a new line.\n";
  std::cout << "Type \\q to quit.\n\n";

  while (true)
  {
    std::string message;
    std::string line;

    std::cout << ">>> begin request\n";

    bool saw_empty_line = false;

    while (true)
    {
      if (!std::getline(std::cin, line))
        return 0;

      if (line == "\\q")
        return 0;

      if (line == "\\send")
        break;

      // HTTP line
      message += line + "\r\n";

      // Detect end of headers (empty line)
      if (line.empty())
      {
        if (saw_empty_line)
          break;
        saw_empty_line = true;
      }
      else
      {
        saw_empty_line = false;
      }
    }

    // Ensure final CRLF (in case user used \send)
    if (message.size() < 4 || message.substr(message.size() - 4) != "\r\n\r\n")
    {
      message += "\r\n";
    }

    std::cout << ">>> sending request (" << message.size() << " bytes)\n";

    if (!client.Ping(message))
    {
      Logger::Log(LogLevel::ERROR, "Client: send failed, server closed connection");
      break;
    }

    std::this_thread::sleep_for(200ms);

    std::cout << "\n<<< server response\n";

    if (!client.Pong())
    {
      Logger::Log(LogLevel::INFO, "Client: server closed connection");
      break;
    }

    std::cout << "\n--- done ---\n\n";
  }

  return 0;
}
