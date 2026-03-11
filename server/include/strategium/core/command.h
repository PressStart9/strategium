#pragma once

#include <cstdint>
#include <memory>
#include "strategium/core/types.h"

namespace strategium {

class GameState;

class Command {
public:
  Command() = default;
  virtual ~Command() = default;

  uint64_t getId() const { return id_; }
  int getPlayerId() const { return player_id_; }
  CommandTag getTag() const { return tag_; }
  int getTick() const { return tick_; }

  void setId(uint64_t id) { id_ = id; }
  void setPlayerId(int id) { player_id_ = id; }
  void setTag(CommandTag tag) { tag_ = tag; }
  void setTick(int tick) { tick_ = tick; }
  void setGameState(GameState* state) { game_state_ = state; }

  virtual bool validate() const = 0;
  virtual bool execute() = 0;

protected:
  uint64_t id_ = 0;
  int player_id_ = -1;
  CommandTag tag_ = CommandTag::None;
  int tick_ = 0;
  GameState* game_state_ = nullptr;
};

}  // namespace strategium
