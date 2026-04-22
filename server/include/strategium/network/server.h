#pragma once

#include <boost/asio.hpp>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <unordered_set>
#include <chrono>
#include "strategium/game/game_room.h"
#include "strategium/game/game_manager.h"
#include "strategium/network/delta_state.h"

namespace strategium {

class Session;

class Server {
public:
  Server(boost::asio::io_context& io_context, short port);

  void start();
  void stop();

  void addSession(std::shared_ptr<Session> session);
  void removeSession(int player_id);

  Session* getSession(int player_id);

  void broadcastState(const GameState& state, int room_id);
  void broadcastDelta(const DeltaState& delta,
                      const GameState& previous_state,
                      const GameState& current_state,
                      int room_id);
  void broadcastToRoom(const std::string& data, int room_id);
  void configureRoomCallbacks(int room_id);
  bool startRoomIfReady(int room_id);
  bool requestRoomStart(int room_id, int requested_by_player_id);

  boost::asio::io_context& getIoContext() { return io_context_; }
  
  int generatePlayerId();

private:
  void doAccept();
  void cancelRoomStartCountdown(int room_id);

  boost::asio::ip::tcp::socket socket_;
  boost::asio::ip::tcp::acceptor acceptor_;
  boost::asio::io_context& io_context_;

  std::unordered_map<int, std::shared_ptr<Session>> sessions_;
  std::unordered_map<int, std::unordered_set<int>> room_sessions_;  // room_id -> player_ids
  std::unordered_map<int, std::shared_ptr<boost::asio::steady_timer>> room_start_timers_;
  std::unordered_set<int> finished_room_notifications_;
  std::mutex mutex_;

  short port_;
  bool running_ = false;
  int next_player_id_ = 1;
};

}  // namespace strategium
