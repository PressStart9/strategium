#pragma once

#include <boost/asio.hpp>
#include <atomic>
#include <memory>
#include <string>
#include <rapidjson/document.h>
#include "strategium/game/game_room.h"
#include "strategium/core/command.h"
#include "strategium/network/delta_state.h"

namespace strategium {

class GameState;
class Server;

class Session : public std::enable_shared_from_this<Session> {
public:
  Session(boost::asio::ip::tcp::socket socket, Server& server);

  void start();
  void stop();
  void send(const std::string& data);

  void setGameRoom(GameRoom* room) { game_room_ = room; }
  void setRoomId(int room_id) { room_id_ = room_id; }
  void setPlayerId(int id) { player_id_ = id; }

  int getPlayerId() const { return player_id_; }
  int getRoomId() const { return room_id_; }

  void sendGameState(const GameState& state);
  void sendDeltaState(const DeltaState& delta,
                      const GameState& previous_state,
                      const GameState& current_state);

private:
  void doRead();
  void doWrite(const std::string& data);
  void handleMessage(const std::string& data);

  void handleRegister(const rapidjson::Document& doc);
  void handleCommand(const rapidjson::Document& doc);
  void handleStartGame(const rapidjson::Document& doc);
  std::unique_ptr<Command> parseCommand(const std::string& type, const rapidjson::Document& doc);
  void sendError(const std::string& message);
  void sendCommandAck();
  void sendRoomJoined(int room_id);

  boost::asio::ip::tcp::socket socket_;
  Server& server_;
  GameRoom* game_room_ = nullptr;
  int room_id_ = -1;
  int player_id_ = -1;
  std::atomic<bool> stopped_{false};
  bool use_deltas_ = true;
  ClientStateCache state_cache_;
  
  // Буфер для чтения с разделителем
  boost::asio::streambuf read_buffer_;
  static constexpr size_t max_message_size = 65536;  // 64 KB max message size
  
  // Буфер для записи (цепочка async_write)
  std::deque<std::string> write_queue_;
  bool write_in_progress_ = false;

  void checkMessageSize(size_t additional_bytes);
  void doWrite();
};

}  // namespace strategium
