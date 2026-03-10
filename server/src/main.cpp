#include <iostream>
#include <thread>
#include <vector>
#include <csignal>
#include <atomic>
#include <boost/asio.hpp>
#include "strategium/network/server.h"
#include "strategium/game/game_room.h"

using namespace strategium;

namespace {
  std::atomic<bool> g_running{true};
  boost::asio::io_context* g_io_context = nullptr;
}

void signalHandler(int /*signal*/) {
  g_running = false;
  if (g_io_context) {
    g_io_context->stop();
  }
}

int main() {
  std::cout << "Strategium Server v0.1.0\n";
  std::cout << "========================\n\n";

  std::signal(SIGINT, signalHandler);
  std::signal(SIGTERM, signalHandler);

  try {
    boost::asio::io_context io_context;
    g_io_context = &io_context;

    short port = 8080;
    Server server(io_context, port);

    std::cout << "Server listening on port " << port << "\n";
    std::cout << "Press Ctrl+C to stop\n\n";

    server.start();

    std::vector<std::thread> threads;
    const int thread_pool_size = 4;

    for (int i = 0; i < thread_pool_size; ++i) {
      threads.emplace_back([&io_context]() {
        try {
          io_context.run();
        } catch (const std::exception& e) {
          std::cerr << "Thread exception: " << e.what() << "\n";
        }
      });
    }

    std::cout << "Server started with " << thread_pool_size << " worker threads\n";

    for (auto& thread : threads) {
      if (thread.joinable()) {
        thread.join();
      }
    }

  } catch (const std::exception& e) {
    std::cerr << "Server error: " << e.what() << "\n";
    return 1;
  }

  std::cout << "\nServer stopped\n";
  return 0;
}
