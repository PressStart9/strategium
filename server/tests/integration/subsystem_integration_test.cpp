#include <gtest/gtest.h>
#include "test_helpers.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/attack_command.h"

using namespace strategium;
using namespace strategium::test;

class CommandPipelineTest : public TestFixture {};
class VictoryConditionTest : public TestFixture {};

TEST_F(CommandPipelineTest, MoveCommandViaRoom) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  uint64_t worker_id = worker->getId();
  world.addEntity(worker);
  
  auto cmd = std::make_unique<MoveCommand>();
  cmd->setUnitId(worker_id);
  cmd->setTarget(6, 5);
  cmd->setPlayerId(1);
  
  room->pushCommand(std::move(cmd));
  room->tick();
  
  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(CommandPipelineTest, MoveCommandInvalidNoUnit) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);
  
  auto cmd = createMoveCommand(999, 10, 10);
  cmd->setGameState(&room->getState());
  
  EXPECT_FALSE(cmd->execute());
}

TEST_F(CommandPipelineTest, BuildCommandViaRoom) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);
  
  GameState& state = room->getState();
  Player player(1, "Builder", 0xFF0000);
  Resources res;
  res.food = 100;
  res.stone = 50;
  player.setResources(res);
  state.addPlayer(player);
  
  auto cmd = std::make_unique<BuildCommand>();
  cmd->setBuilderId(worker->getId());
  cmd->setBuildingType(BuildingType::Wall);
  cmd->setBuildPosition(10, 10);
  cmd->setPlayerId(1);
  
  room->pushCommand(std::move(cmd));
  room->tick();
  
  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(CommandPipelineTest, ProduceCommandViaRoom) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto hall = createMainHall(0, 0);
  hall->setOwnerId(1);
  world.addEntity(hall);
  
  GameState& state = room->getState();
  Player player(1, "Producer", 0xFF0000);
  state.addPlayer(player);
  
  for (int i = 0; i < 10; ++i) {
    hall->update(i);
  }
  
  auto cmd = std::make_unique<ProduceCommand>();
  cmd->setBuildingId(hall->getId());
  cmd->setUnitType(UnitType::Worker);
  cmd->setPlayerId(1);
  
  room->pushCommand(std::move(cmd));
  room->tick();
  
  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(CommandPipelineTest, AttackCommandViaRoom) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto hall = createMainHall(10, 10);
  hall->setOwnerId(2);
  hall->setHealth(100);
  world.addEntity(hall);
  
  auto warrior = createWarrior(5, 5);
  warrior->setOwnerId(1);
  warrior->setDamage(10);
  world.addEntity(warrior);
  
  uint64_t hall_id = hall->getId();
  uint64_t warrior_id = warrior->getId();
  
  auto cmd = std::make_unique<AttackCommand>();
  cmd->setAttackerId(warrior_id);
  cmd->setTargetId(hall_id);
  cmd->setPlayerId(1);
  
  room->pushCommand(std::move(cmd));
  room->tick();
  
  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(CommandPipelineTest, CommandValidatesUnitOwner) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto worker = createWorker(5, 5);
  worker->setOwnerId(99);
  world.addEntity(worker);
  
  auto cmd = std::make_unique<MoveCommand>();
  cmd->setUnitId(worker->getId());
  cmd->setTarget(10, 10);
  cmd->setPlayerId(1);
  
  room->pushCommand(std::move(cmd));
  room->tick();
  
  EXPECT_EQ(worker->getState(), UnitState::Idle);
}

TEST_F(VictoryConditionTest, LastPlayerStandingWins) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);
  
  EXPECT_FALSE(room->isFinished());
  
  Player* p2 = room->getState().getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);
  
  room->tick();
  
  EXPECT_TRUE(room->isFinished());
  EXPECT_FALSE(room->isRunning());
}

TEST_F(VictoryConditionTest, GameContinuesWithMultipleActivePlayers) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  Player player3(3, "Player3", 0x0000FF);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);
  room->getState().addPlayer(player3);
  
  Player* p2 = room->getState().getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);
  
  room->tick();
  
  EXPECT_FALSE(room->isFinished());
  EXPECT_TRUE(room->isRunning());
}

TEST_F(VictoryConditionTest, GameEndsWithNoActivePlayers) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);
  
  Player* p1 = room->getState().getPlayer(1);
  Player* p2 = room->getState().getPlayer(2);
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  p1->setStatus(PlayerStatus::Defeated);
  p2->setStatus(PlayerStatus::Defeated);
  
  room->tick();
  
  EXPECT_TRUE(room->isFinished());
  EXPECT_FALSE(room->isRunning());
}

TEST_F(VictoryConditionTest, VictoryCallbackCalled) {
  bool victory_callback_called = false;
  
  auto room = createTestRoom(1, 4);
  room->setStateCallback([&victory_callback_called](const GameState& state) {
    if (state.getPlayers().size() > 0) {
      int active_count = 0;
      for (const auto& player : state.getPlayers()) {
        if (player.getStatus() == PlayerStatus::Active) {
          active_count++;
        }
      }
      if (active_count <= 1) {
        victory_callback_called = true;
      }
    }
  });
  
  room->start();
  room->getState().getWorld().initialize(30, 20);
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);
  
  Player* p2 = room->getState().getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);
  
  room->tick();
  
  EXPECT_TRUE(victory_callback_called);
}

TEST_F(VictoryConditionTest, StopCalledOnVictory) {
  auto room = createTestRoom(1, 2);
  room->start();
  room->getState().getWorld().initialize(30, 20);
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);
  
  EXPECT_TRUE(room->isRunning());
  
  Player* p2 = room->getState().getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);
  
  room->tick();
  
  EXPECT_FALSE(room->isRunning());
  EXPECT_TRUE(room->isFinished());
}
