#pragma once

#include <gtest/gtest.h>
#include "strategium/game/game_room.h"
#include "strategium/game/game_manager.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/core/player.h"
#include "strategium/core/command.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/network/delta_state.h"

namespace strategium {
namespace test {

class TestFixture : public ::testing::Test {
protected:
  void SetUp() override {
    state_callback_called_ = false;
    delta_callback_called_ = false;
  }

  void TearDown() override {
  }

  std::unique_ptr<GameRoom> createTestRoom(int id = 1, int max_players = 4) {
    auto room = std::make_unique<GameRoom>(id, max_players);
    room->setTestMode(true);
    room->setEnableDeltas(true);
    room->setStateCallback([this](const GameState& state) {
      state_callback_called_ = true;
      last_state_ = state;
    });
    room->setDeltaCallback([this](const DeltaState& delta) {
      delta_callback_called_ = true;
      last_delta_ = delta;
    });
    return room;
  }

  std::shared_ptr<Worker> createWorker(int x = 0, int y = 0) {
    auto worker = std::make_shared<Worker>();
    worker->setPosition(x, y);
    return worker;
  }

  std::shared_ptr<Warrior> createWarrior(int x = 0, int y = 0) {
    auto warrior = std::make_shared<Warrior>();
    warrior->setPosition(x, y);
    return warrior;
  }

  std::shared_ptr<MainHall> createMainHall(int x = 0, int y = 0) {
    auto hall = std::make_shared<MainHall>();
    hall->setPosition(x, y);
    return hall;
  }

  Player createTestPlayer(int id = 1, const std::string& name = "TestPlayer") {
    return Player(id, name, 0xFF0000);
  }

  std::unique_ptr<MoveCommand> createMoveCommand(uint64_t unit_id, int x, int y, int player_id = 1) {
    auto cmd = std::make_unique<MoveCommand>();
    cmd->setUnitId(unit_id);
    cmd->setTarget(x, y);
    cmd->setPlayerId(player_id);
    return cmd;
  }

  bool stateCallbackCalled() const { return state_callback_called_; }
  bool deltaCallbackCalled() const { return delta_callback_called_; }
  const GameState& lastState() const { return last_state_; }
  const DeltaState& lastDelta() const { return last_delta_; }

  void resetCallbacks() {
    state_callback_called_ = false;
    delta_callback_called_ = false;
  }

private:
  bool state_callback_called_ = false;
  bool delta_callback_called_ = false;
  GameState last_state_;
  DeltaState last_delta_;
};

}  // namespace test
}  // namespace strategium
