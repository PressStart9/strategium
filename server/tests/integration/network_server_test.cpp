#include <gtest/gtest.h>
#include <boost/asio.hpp>
#include <thread>
#include <chrono>
#include <memory>
#include <string>
#include <set>
#include "strategium/network/server.h"
#include "strategium/network/session.h"
#include "strategium/game/game_manager.h"

using namespace strategium;
using namespace std::chrono_literals;

class NetworkServerTest : public ::testing::Test {
protected:
  boost::asio::io_context io_context_;
  std::unique_ptr<Server> server_;
  std::unique_ptr<boost::asio::io_context::work> work_;
  std::vector<std::thread> threads_;
  short port_ = 18080;

  void SetUp() override {
    GameManager::instance().stopRoom(1);
    port_ = 18080 + (rand() % 1000);
  }

  void TearDown() override {
    if (server_) {
      server_->stop();
      server_.reset();
    }
    work_.reset();
    io_context_.stop();
    for (auto& thread : threads_) {
      if (thread.joinable()) {
        thread.join();
      }
    }
    threads_.clear();
  }

  void startServer() {
    server_ = std::make_unique<Server>(io_context_, port_);
    work_ = std::make_unique<boost::asio::io_context::work>(io_context_);
    
    for (int i = 0; i < 2; ++i) {
      threads_.emplace_back([this]() {
        try {
          io_context_.run();
        } catch (const std::exception& e) {}
      });
    }
    
    std::this_thread::sleep_for(200ms);
  }
};

TEST_F(NetworkServerTest, ServerStartsSuccessfully) {
  EXPECT_NO_THROW({
    startServer();
  });

  EXPECT_TRUE(server_ != nullptr);
}

TEST_F(NetworkServerTest, ServerStopsGracefully) {
  startServer();

  EXPECT_NO_THROW({
    server_->stop();
    server_.reset();
  });
}

TEST_F(NetworkServerTest, GenerateUniquePlayerIds) {
  startServer();
  
  std::vector<int> player_ids;
  for (int i = 0; i < 10; ++i) {
    player_ids.push_back(server_->generatePlayerId());
  }

  std::set<int> unique_ids(player_ids.begin(), player_ids.end());
  
  EXPECT_EQ(10, unique_ids.size());
}

TEST_F(NetworkServerTest, PlayerIdsAreSequential) {
  startServer();
  
  int first_id = server_->generatePlayerId();
  int second_id = server_->generatePlayerId();
  int third_id = server_->generatePlayerId();
  
  EXPECT_EQ(first_id + 1, second_id);
  EXPECT_EQ(second_id + 1, third_id);
}

TEST_F(NetworkServerTest, ServerHasIoContext) {
  startServer();
  
  EXPECT_NE(&server_->getIoContext(), nullptr);
}

TEST_F(NetworkServerTest, BroadcastToNonExistentRoom) {
  startServer();
  
  GameState state;
  state.setTick(1);
  
  EXPECT_NO_THROW({
    server_->broadcastState(state, 999);
  });
}

TEST_F(NetworkServerTest, BroadcastEmptyToRoom) {
  startServer();
  
  EXPECT_NO_THROW({
    server_->broadcastToRoom("test", 999);
  });
}

TEST_F(NetworkServerTest, GetNonExistentSession) {
  startServer();
  
  EXPECT_EQ(server_->getSession(999), nullptr);
}

TEST_F(NetworkServerTest, AddAndRemoveSession) {
  startServer();
  
  auto mock_socket = std::make_unique<boost::asio::ip::tcp::socket>(io_context_);
  auto session = std::make_shared<Session>(std::move(*mock_socket), *server_);
  session->setPlayerId(1);
  session->setRoomId(1);
  
  server_->addSession(session);
  
  EXPECT_NE(server_->getSession(1), nullptr);
  
  server_->removeSession(1);
  
  EXPECT_EQ(server_->getSession(1), nullptr);
}

class NetworkServerStressTest : public NetworkServerTest {
};

TEST_F(NetworkServerStressTest, GenerateManyUniqueIds) {
  startServer();
  
  const int num_ids = 100;
  std::vector<int> player_ids;
  player_ids.reserve(num_ids);
  
  for (int i = 0; i < num_ids; ++i) {
    player_ids.push_back(server_->generatePlayerId());
  }
  
  std::set<int> unique_ids(player_ids.begin(), player_ids.end());
  
  EXPECT_EQ(num_ids, unique_ids.size());
}

TEST_F(NetworkServerStressTest, ConcurrentIdGeneration) {
  startServer();
  
  const int num_threads = 4;
  const int ids_per_thread = 25;
  std::vector<std::thread> threads;
  std::mutex mutex;
  std::vector<int> all_ids;
  
  for (int t = 0; t < num_threads; ++t) {
    threads.emplace_back([this, &mutex, &all_ids, ids_per_thread]() {
      std::vector<int> local_ids;
      for (int i = 0; i < ids_per_thread; ++i) {
        local_ids.push_back(server_->generatePlayerId());
      }
      std::lock_guard<std::mutex> lock(mutex);
      all_ids.insert(all_ids.end(), local_ids.begin(), local_ids.end());
    });
  }
  
  for (auto& thread : threads) {
    if (thread.joinable()) {
      thread.join();
    }
  }
  
  std::set<int> unique_ids(all_ids.begin(), all_ids.end());
  
  EXPECT_EQ(num_threads * ids_per_thread, unique_ids.size());
}
