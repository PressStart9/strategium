#include "strategium/game/game_room.h"
#include "strategium/game/game_manager.h"
#include <thread>
#include <chrono>

namespace strategium {

GameRoom::GameRoom(int id, int max_players)
    : id_(id), max_players_(max_players) {}

void GameRoom::addPlayer(const Player& player) {
  std::lock_guard<std::mutex> lock(mutex_);
  state_.addPlayer(player);
}

void GameRoom::removePlayer(int player_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  Player* player = state_.getPlayer(player_id);
  if (player) {
    player->setStatus(PlayerStatus::Disconnected);
  }
}

void GameRoom::pushCommand(std::unique_ptr<Command> command) {
  std::lock_guard<std::mutex> lock(mutex_);
  command_queue_.push(std::move(command));
}

void GameRoom::start() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (is_running_) {
    return;
  }

  is_running_ = true;
  is_finished_ = false;
  
  if (state_.getWorld().getMap().getWidth() == 0) {
    state_.getWorld().initialize(32, 32);
  }

  game_thread_ = std::thread(&GameRoom::gameLoop, this);
}

void GameRoom::stop() {
  is_running_ = false;
  is_finished_ = true;

  if (game_thread_.joinable()) {
    game_thread_.join();
  }
}

void GameRoom::gameLoop() {
  auto tick_duration = std::chrono::microseconds(1000000 / tick_rate_);
  auto next_tick = std::chrono::steady_clock::now();

  while (is_running_) {
    tick();

    next_tick += tick_duration;
    std::this_thread::sleep_until(next_tick);
  }
}

void GameRoom::tick() {
  if (!is_running_) {
    return;
  }

  {
    std::lock_guard<std::mutex> lock(mutex_);

    int current_tick = state_.getTick();
    state_.setTick(current_tick + 1);

    processCommands();
    state_.getWorld().update(current_tick);
    state_.getWorld().updateResources(state_);
    checkVictoryCondition();
  }

  if (state_callback_) {
    state_callback_(state_);
  }
}

void GameRoom::processCommands() {
  while (!command_queue_.empty()) {
    auto command = std::move(command_queue_.front());
    command_queue_.pop();
    
    command->setGameState(&state_);
    if (command->validate()) {
      command->execute();
    }
  }
}

void GameRoom::checkVictoryCondition() {
  int active_count = state_.getActivePlayerCount();
  if (active_count == 0 || (active_count == 1 && getPlayerCount() > 1)) {
    is_finished_ = true;
    is_running_ = false;
    
    if (state_callback_) {
      state_callback_(state_);
    }
  }
}

}  // namespace strategium
