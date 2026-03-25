#include "strategium/game/game_state.h"

namespace strategium {

Player* GameState::getPlayer(int id) {
  for (auto& player : players_) {
    if (player.getId() == id) {
      return &player;
    }
  }
  return nullptr;
}

const Player* GameState::getPlayer(int id) const {
  for (const auto& player : players_) {
    if (player.getId() == id) {
      return &player;
    }
  }
  return nullptr;
}

int GameState::getActivePlayerCount() const {
  int count = 0;
  for (const auto& player : players_) {
    if (player.isAlive()) {
      ++count;
    }
  }
  return count;
}

}  // namespace strategium
