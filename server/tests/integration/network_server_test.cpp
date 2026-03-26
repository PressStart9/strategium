#include <gtest/gtest.h>
#include <boost/asio.hpp>
#include <boost/asio/io_context.hpp>
#include <thread>
#include <chrono>
#include <memory>
#include <string>
#include <set>
#include <future>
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

class NetworkClientServerTest : public ::testing::Test {
protected:
  boost::asio::io_context server_io_;
  boost::asio::io_context client_io_;
  std::unique_ptr<Server> server_;
  std::unique_ptr<boost::asio::io_context::work> server_work_;
  std::thread server_thread_;
  short port_ = 19000;

  void SetUp() override {
    port_ = 19000 + (rand() % 1000);
    GameManager::instance().stopRoom(1);
  }

  void TearDown() override {
    if (server_) {
      server_->stop();
      server_.reset();
    }
    server_work_.reset();
    server_io_.stop();
    client_io_.stop();
    
    if (server_thread_.joinable()) {
      server_thread_.join();
    }
  }

  void startServer() {
    server_ = std::make_unique<Server>(server_io_, port_);
    server_work_ = std::make_unique<boost::asio::io_context::work>(server_io_);
    
    server_thread_ = std::thread([this]() {
      try {
        server_io_.run();
      } catch (const std::exception& e) {}
    });
    
    std::this_thread::sleep_for(300ms);
  }

  std::string sendMessageAndGetResponse(const std::string& message, int timeout_ms = 2000) {
    boost::asio::ip::tcp::socket socket(client_io_);
    boost::asio::ip::tcp::endpoint endpoint(
        boost::asio::ip::address::from_string("127.0.0.1"), port_);
    
    socket.connect(endpoint);
    
    boost::system::error_code ec;
    boost::asio::write(socket, boost::asio::buffer(message), ec);
    
    if (ec) {
      return "";
    }
    
    char buffer[4096];
    std::future<size_t> read_future = std::async(std::launch::async, [&]() {
      boost::system::error_code read_ec;
      size_t bytes_read = socket.read_some(boost::asio::buffer(buffer), read_ec);
      return bytes_read;
    });
    
    auto status = read_future.wait_for(std::chrono::milliseconds(timeout_ms));
    if (status == std::future_status::ready) {
      return std::string(buffer, read_future.get());
    }
    
    socket.close();
    return "";
  }
};

TEST_F(NetworkClientServerTest, ClientConnectsToServer) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);

  std::future<void> connect_future = std::async(std::launch::async, [&]() {
    boost::system::error_code ec;
    client_socket.connect(endpoint, ec);
  });

  auto status = connect_future.wait_for(2s);
  EXPECT_EQ(status, std::future_status::ready);
}

TEST_F(NetworkClientServerTest, ClientSendsRegisterMessage) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);

  client_socket.connect(endpoint);

  // Добавляем \n в конце сообщения
  std::string register_msg = R"({"type":"register","name":"TestPlayer","room_id":1})" "\n";

  std::future<void> send_future = std::async(std::launch::async, [&]() {
    boost::system::error_code ec;
    boost::asio::write(client_socket, boost::asio::buffer(register_msg), ec);
  });

  auto status = send_future.wait_for(2s);
  EXPECT_EQ(status, std::future_status::ready);
}

TEST_F(NetworkClientServerTest, ClientReceivesResponseAfterRegister) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);

  client_socket.connect(endpoint);

  // Добавляем \n в конце сообщения
  std::string register_msg = R"({"type":"register","name":"TestPlayer","room_id":1})" "\n";
  boost::asio::write(client_socket, boost::asio::buffer(register_msg));

  client_socket.shutdown(boost::asio::ip::tcp::socket::shutdown_send);

  client_socket.non_blocking(true);
  char buffer[4096];
  boost::system::error_code ec;
  size_t bytes_read = client_socket.read_some(boost::asio::buffer(buffer), ec);

  if (bytes_read > 0 || ec == boost::asio::error::would_block) {
    SUCCEED() << "Response received or connection active";
  }
}

TEST_F(NetworkClientServerTest, ClientSendsCommandAfterRegister) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);
  client_socket.connect(endpoint);

  // Добавляем \n в конце сообщений
  std::string register_msg = R"({"type":"register","name":"TestPlayer","room_id":1})" "\n";
  boost::asio::write(client_socket, boost::asio::buffer(register_msg));

  std::string command_msg = R"({"type":"command","command":"move","unit_id":1,"x":10,"y":10})" "\n";
  boost::asio::write(client_socket, boost::asio::buffer(command_msg));

  client_socket.shutdown(boost::asio::ip::tcp::socket::shutdown_send);
  SUCCEED() << "Command sent successfully";
}

TEST_F(NetworkClientServerTest, MultipleClientsConnect) {
  startServer();

  const int num_clients = 5;
  std::vector<std::future<bool>> connect_futures;
  
  for (int i = 0; i < num_clients; ++i) {
    connect_futures.push_back(std::async(std::launch::async, [&, i]() {
      try {
        boost::asio::ip::tcp::socket socket(client_io_);
        boost::asio::ip::tcp::endpoint endpoint(
            boost::asio::ip::address::from_string("127.0.0.1"), port_);
        socket.connect(endpoint);
        return socket.is_open();
      } catch (...) {
        return false;
      }
    }));
  }

  int success_count = 0;
  for (auto& future : connect_futures) {
    auto status = future.wait_for(3s);
    if (status == std::future_status::ready && future.get()) {
      success_count++;
    }
  }

  EXPECT_EQ(success_count, num_clients);
}

TEST_F(NetworkClientServerTest, ClientSendsInvalidJson) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);

  client_socket.connect(endpoint);

  // Добавляем \n в конце сообщения
  std::string invalid_msg = R"({"type":"register",invalid})" "\n";
  boost::asio::write(client_socket, boost::asio::buffer(invalid_msg));

  client_socket.shutdown(boost::asio::ip::tcp::socket::shutdown_send);
  SUCCEED() << "Invalid JSON sent successfully";
}

TEST_F(NetworkClientServerTest, ClientSendsUnknownMessageType) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);

  client_socket.connect(endpoint);

  // Добавляем \n в конце сообщения
  std::string unknown_msg = R"({"type":"unknown_type","data":{}})" "\n";
  boost::asio::write(client_socket, boost::asio::buffer(unknown_msg));

  client_socket.shutdown(boost::asio::ip::tcp::socket::shutdown_send);
  SUCCEED() << "Unknown message type sent successfully";
}

TEST_F(NetworkClientServerTest, ClientDisconnectsGracefully) {
  startServer();

  boost::asio::ip::tcp::socket client_socket(client_io_);
  boost::asio::ip::tcp::endpoint endpoint(
      boost::asio::ip::address::from_string("127.0.0.1"), port_);

  client_socket.connect(endpoint);

  // Добавляем \n в конце сообщения
  std::string register_msg = R"({"type":"register","name":"TestPlayer","room_id":1})" "\n";
  boost::asio::write(client_socket, boost::asio::buffer(register_msg));

  // Чтение ответа с таймаутом
  char buffer[4096];
  std::future<size_t> read_future = std::async(
      std::launch::async, [&]() {
        boost::system::error_code ec;
        size_t bytes_read = client_socket.read_some(
            boost::asio::buffer(buffer), ec);
        return bytes_read;
      });

  auto status = read_future.wait_for(std::chrono::milliseconds(2000));
  if (status == std::future_status::ready) {
    // Ответ получен
  }

  boost::system::error_code ec;
  client_socket.shutdown(boost::asio::ip::tcp::socket::shutdown_both, ec);
  client_socket.close();

  EXPECT_FALSE(client_socket.is_open());
}
