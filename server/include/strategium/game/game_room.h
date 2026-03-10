#pragma once

#include <queue>
#include <memory>
#include <mutex>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>
#include "strategium/game/game_state.h"
#include "strategium/core/command.h"

namespace strategium {

class GameRoom {
public:
  static constexpr int kDefaultTickRate = 20;

  using StateCallback = std::function<void(const GameState&)>;

  GameRoom() = default;
  GameRoom(int id, int max_players);

  int getId() const { return id_; }
  int getMaxPlayers() const { return max_players_; }
  int getPlayerCount() const { return static_cast<int>(state_.getPlayers().size()); }
  bool isFull() const { return getPlayerCount() >= max_players_; }
  bool isRunning() const { return is_running_; }
  bool isFinished() const { return is_finished_; }

  void addPlayer(const Player& player);
  void removePlayer(int player_id);

  void pushCommand(std::unique_ptr<Command> command);
  void start();
  void stop();
  void tick();

  const GameState& getState() const { return state_; }
  GameState& getState() { return state_; }

  void setStateCallback(StateCallback callback) { state_callback_ = callback; }
  void setTickRate(int tick_rate) { tick_rate_ = tick_rate; }

private:
  void processCommands();
  void checkVictoryCondition();
  void gameLoop();

  int id_ = 0;
  int max_players_ = 4;
  int tick_rate_ = kDefaultTickRate;
  GameState state_;
  std::queue<std::unique_ptr<Command>> command_queue_;
  std::mutex mutex_;
  std::thread game_thread_;
  std::atomic<bool> is_running_{false};
  std::atomic<bool> is_finished_{false};
  StateCallback state_callback_;
};

}  // namespace strategium
