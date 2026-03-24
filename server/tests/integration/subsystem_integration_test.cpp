#include <gtest/gtest.h>
#include "test_helpers.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/attack_command.h"

using namespace strategium;
using namespace strategium::test;

class CommandPipelineTest : public TestFixture {};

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
  EXPECT_EQ(worker->getState(), UnitState::Moving);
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
  EXPECT_EQ(world.getEntities().size(), 3);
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
  EXPECT_EQ(world.getEntities().size(), 3);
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
  EXPECT_EQ(warrior->getState(), UnitState::Fighting);
  EXPECT_EQ(warrior->getTargetEntityId(), hall_id);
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

class VictoryConditionTest : public TestFixture {};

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

TEST_F(VictoryConditionTest, VictoryWhenOnlyOneMainHallRemains) {
  auto room = createTestRoom(1, 2);
  room->start();
  room->getState().getWorld().initialize(30, 20);

  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);

  auto hall1 = createMainHall(0, 0);
  hall1->setOwnerId(1);
  auto hall2 = createMainHall(25, 25);
  hall2->setOwnerId(2);
  hall2->setHealth(0);

  room->getState().getWorld().addEntity(hall1);
  room->getState().getWorld().addEntity(hall2);

  room->tick();

  EXPECT_TRUE(room->isFinished());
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

class ResourceManagementTest : public TestFixture {};

TEST_F(ResourceManagementTest, PlayerSpendsResourcesOnBuild) {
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
  res.stone = 100;
  player.setResources(res);
  state.addPlayer(player);

  auto cmd = std::make_unique<BuildCommand>();
  cmd->setBuilderId(worker->getId());
  cmd->setBuildingType(BuildingType::Wall);
  cmd->setBuildPosition(10, 10);
  cmd->setPlayerId(1);

  room->pushCommand(std::move(cmd));
  room->tick();

  Player* p = state.getPlayer(1);
  EXPECT_EQ(p->getResources().food, 100);
  EXPECT_EQ(p->getResources().stone, 90);
}

TEST_F(ResourceManagementTest, PlayerSpendsResourcesOnProduce) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  auto hall = createMainHall(0, 0);
  hall->setOwnerId(1);
  world.addEntity(hall);

  GameState& state = room->getState();
  Player player(1, "Producer", 0xFF0000);
  Resources res;
  res.food = 200;
  res.stone = 100;
  player.setResources(res);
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

  Player* p = state.getPlayer(1);
  EXPECT_EQ(p->getResources().food, 150);
  EXPECT_EQ(p->getResources().stone, 100);
}

TEST_F(ResourceManagementTest, BuildFailsWithInsufficientResources) {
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
  res.food = 0;
  res.stone = 5;
  player.setResources(res);
  state.addPlayer(player);

  auto cmd = std::make_unique<BuildCommand>();
  cmd->setBuilderId(worker->getId());
  cmd->setBuildingType(BuildingType::Wall);
  cmd->setBuildPosition(10, 10);
  cmd->setPlayerId(1);

  room->pushCommand(std::move(cmd));
  room->tick();

  Player* p = state.getPlayer(1);
  EXPECT_EQ(p->getResources().stone, 5);
  EXPECT_EQ(world.getEntities().size(), 2);
}

class CombatIntegrationTest : public TestFixture {};

TEST_F(CombatIntegrationTest, WarriorAttacksEnemyMainHall) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  auto hall = createMainHall(10, 10);
  hall->setOwnerId(2);
  hall->setHealth(500);
  world.addEntity(hall);

  auto warrior = createWarrior(9, 10);
  warrior->setOwnerId(1);
  warrior->setState(UnitState::Fighting);
  world.addEntity(warrior);

  warrior->setTargetEntityId(hall->getId());

  room->tick();
  room->tick();
  room->tick();
  room->tick();
  room->tick();
  room->tick();

  EXPECT_LT(hall->getHealth(), 500);
}

TEST_F(CombatIntegrationTest, WarriorAutoAttacksNearbyEnemy) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  auto enemy = createWarrior(10, 11);
  enemy->setOwnerId(2);
  enemy->setHealth(100);
  world.addEntity(enemy);

  auto warrior = createWarrior(10, 10);
  warrior->setOwnerId(1);
  warrior->setState(UnitState::Idle);
  world.addEntity(warrior);

  room->tick();

  EXPECT_EQ(warrior->getState(), UnitState::Fighting);
  EXPECT_EQ(warrior->getTargetEntityId(), enemy->getId());
  EXPECT_LT(enemy->getHealth(), 100);
}

TEST_F(CombatIntegrationTest, DeadUnitRemovedFromWorld) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  auto enemy = createWarrior(10, 11);
  enemy->setOwnerId(2);
  enemy->setHealth(10);
  world.addEntity(enemy);

  auto warrior = createWarrior(10, 10);
  warrior->setOwnerId(1);
  warrior->setState(UnitState::Fighting);
  world.addEntity(warrior);

  warrior->setTargetEntityId(enemy->getId());

  for (int i = 0; i < 10; ++i) {
    room->tick();
  }

  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(world.getEntity(enemy->getId()), nullptr);
}
