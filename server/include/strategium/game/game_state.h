#pragma once

#include <vector>
#include <memory>
#include "strategium/core/player.h"
#include "strategium/world/world.h"
#include "strategium/core/command.h"

namespace strategium {

class GameState {
public:
  GameState() = default;

  int getTick() const { return tick_; }
  const std::vector<Player>& getPlayers() const { return players_; }
  const World& getWorld() const { return world_; }

  void setTick(int tick) { tick_ = tick; }
  void addPlayer(const Player& player) { players_.push_back(player); }
  World& getWorld() { return world_; }

  Player* getPlayer(int id);
  const Player* getPlayer(int id) const;

  int getActivePlayerCount() const;

private:
  int tick_ = 0;
  std::vector<Player> players_;
  World world_;
};

}  // namespace strategium
