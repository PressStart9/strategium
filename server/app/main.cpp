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
  g_running.store(false, std::memory_order_relaxed);
  if (g_io_context) {
    g_io_context->stop();
  }
}

int main() {
  std::cout << "Strategium Server\n";

  std::signal(SIGINT, signalHandler);
  std::signal(SIGTERM, signalHandler);

  try {
    boost::asio::io_context io_context;
    g_io_context = &io_context;

    short port = 8080;
    Server server(io_context, port);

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

  while (g_running.load(std::memory_order_relaxed)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  std::cout << "\nServer stopped\n";
  return 0;
}
