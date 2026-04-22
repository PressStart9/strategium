#pragma once

#include <queue>
#include <memory>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>
#include <unordered_map>
#include "strategium/game/game_state.h"
#include "strategium/core/command.h"
#include "strategium/network/delta_state.h"

namespace strategium {

class GameRoom {
public:
  static constexpr int kDefaultTickRate = 2;

  using StateCallback = std::function<void(const GameState&)>;
  using DeltaCallback = std::function<void(const DeltaState&, const GameState&, const GameState&)>;

  GameRoom() = default;
  GameRoom(int id, int max_players);

  int getId() const { return id_; }
  int getMaxPlayers() const { return max_players_; }
  int getPlayerCount() const;
  bool isFull() const { return getPlayerCount() >= max_players_; }
  bool isRunning() const { return is_running_.load(std::memory_order_acquire); }
  bool isFinished() const { return is_finished_.load(std::memory_order_acquire); }

  void addPlayer(const Player& player);
  void removePlayer(int player_id);

  void pushCommand(std::unique_ptr<Command> command);
  void start();
  void stop();
  void tick();

  const GameState& getState() const { return state_; }
  GameState& getState() { return state_; }

  void setStateCallback(StateCallback callback) { state_callback_ = callback; }
  void setDeltaCallback(DeltaCallback callback) { delta_callback_ = callback; }
  void setDeltaCallback(std::function<void(const DeltaState&)> callback) {
    delta_callback_ = [callback = std::move(callback)](const DeltaState& delta,
                                                       const GameState&,
                                                       const GameState&) {
      callback(delta);
    };
  }
  void setTickRate(int tick_rate) { tick_rate_ = tick_rate; }
  void setTestMode(bool test_mode) { test_mode_ = test_mode; }
  void setEnableDeltas(bool enable) { enable_deltas_ = enable; }

private:
  void initializeMatchStateLocked();
  void resetToLobbyLocked();
  void processCommands();
  void checkVictoryCondition();
  void gameLoop();
  DeltaState generateDeltaState(const GameState& previous_state, const GameState& current_state);
  void trackEntityChanges(DeltaState& delta, const GameState& previous_state, const GameState& current_state);
  void trackPlayerChanges(DeltaState& delta, const GameState& previous_state, const GameState& current_state);
  void trackCellChanges(DeltaState& delta, const GameState& previous_state, const GameState& current_state);

  int id_ = 0;
  int max_players_ = 4;
  int tick_rate_ = kDefaultTickRate;
  GameState state_;
  GameState previous_state_;
  std::queue<std::unique_ptr<Command>> command_queue_;
  std::mutex mutex_;
  std::thread game_thread_;
  std::atomic<bool> is_running_{false};
  std::atomic<bool> is_finished_{false};
  std::atomic<bool> test_mode_{false};
  std::atomic<bool> enable_deltas_{true};
  StateCallback state_callback_;
  DeltaCallback delta_callback_;
  bool first_tick_ = true;
  bool match_initialized_ = false;
  std::chrono::steady_clock::time_point diagnostics_last_report_ = std::chrono::steady_clock::now();
  int diagnostics_ticks_since_report_ = 0;
};

}  // namespace strategium
