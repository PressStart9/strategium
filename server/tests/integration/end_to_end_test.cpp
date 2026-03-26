#include <gtest/gtest.h>
#include "test_helpers.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/gather_command.h"
#include "strategium/game/game_manager.h"

using namespace strategium;
using namespace strategium::test;

class FullGameSessionTest : public TestFixture {};

TEST_F(FullGameSessionTest, LobbyToGameStart) {
  auto room = createTestRoom(1, 4);

  Player player1(1, "Alice", 0xFF0000);
  Player player2(2, "Bob", 0x00FF00);
  Player player3(3, "Charlie", 0x0000FF);

  room->addPlayer(player1);
  room->addPlayer(player2);
  room->addPlayer(player3);

  EXPECT_EQ(room->getPlayerCount(), 3);
  EXPECT_FALSE(room->isFull());
  EXPECT_FALSE(room->isRunning());

  room->setTestMode(true);
  room->start();

  EXPECT_TRUE(room->isRunning());
  EXPECT_FALSE(room->isFinished());
  EXPECT_GT(room->getState().getWorld().getMap().getWidth(), 0);
}

TEST_F(FullGameSessionTest, EarlyGameResourceGathering) {
  auto room = createTestRoom(1, 4);
  room->setTestMode(true);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(50, 50);

  auto hall = createMainHall(0, 0);
  hall->setOwnerId(1);
  world.addEntity(hall);

  GameState& state = room->getState();
  Player player(1, "Player", 0xFF0000);
  Resources res;
  res.food = 100;
  res.stone = 50;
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

  EXPECT_TRUE(stateCallbackCalled());
  EXPECT_GE(world.getEntities().size(), 2);
}

TEST_F(FullGameSessionTest, MidGameBuilding) {
  auto room = createTestRoom(1, 4);
  room->setTestMode(true);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(50, 50);

  auto worker = createWorker(10, 10);
  worker->setOwnerId(1);
  world.addEntity(worker);

  GameState& state = room->getState();
  Player player(1, "Builder", 0xFF0000);
  Resources res;
  res.food = 50;
  res.stone = 100;
  player.setResources(res);
  state.addPlayer(player);

  auto cmd = std::make_unique<BuildCommand>();
  cmd->setBuilderId(worker->getId());
  cmd->setBuildingType(BuildingType::Storage);
  cmd->setBuildPosition(15, 15);
  cmd->setPlayerId(1);

  room->pushCommand(std::move(cmd));
  room->tick();

  EXPECT_TRUE(stateCallbackCalled());
  EXPECT_GE(world.getEntities().size(), 2);
}

TEST_F(FullGameSessionTest, CombatScenario) {
  auto room = createTestRoom(1, 4);
  room->setTestMode(true);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(50, 50);

  auto hall = createMainHall(10, 10);
  hall->setOwnerId(2);
  hall->setHealth(100);
  world.addEntity(hall);

  auto warrior = createWarrior(10, 11);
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

TEST_F(FullGameSessionTest, CompleteGameLoop) {
  auto room = createTestRoom(1, 2);
  room->setTestMode(true);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 30);

  auto hall1 = createMainHall(0, 0);
  hall1->setOwnerId(1);
  auto hall2 = createMainHall(25, 25);
  hall2->setOwnerId(2);
  world.addEntity(hall1);
  world.addEntity(hall2);

  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room->getState().addPlayer(player1);
  room->getState().addPlayer(player2);

  for (int i = 0; i < 5; ++i) {
    room->tick();
  }

  EXPECT_FALSE(room->isFinished());

  hall2->setHealth(0);
  Player* p2 = room->getState().getPlayer(2);
  if (p2) {
    p2->setStatus(PlayerStatus::Defeated);
  }

  room->tick();

  EXPECT_TRUE(room->isFinished());
}

TEST_F(FullGameSessionTest, FullGameWithAllCommands) {
  auto room = createTestRoom(1, 2);
  room->setTestMode(true);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(50, 50);

  auto hall = createMainHall(0, 0);
  hall->setOwnerId(1);
  world.addEntity(hall);

  GameState& state = room->getState();
  Player player(1, "Player1", 0xFF0000);
  Resources res;
  res.food = 200;
  res.stone = 200;
  player.setResources(res);
  state.addPlayer(player);

  for (int i = 0; i < 10; ++i) {
    hall->update(i);
  }

  auto produce_cmd = std::make_unique<ProduceCommand>();
  produce_cmd->setBuildingId(hall->getId());
  produce_cmd->setUnitType(UnitType::Worker);
  produce_cmd->setPlayerId(1);
  room->pushCommand(std::move(produce_cmd));
  room->tick();

  Entity* worker_entity = nullptr;
  for (auto& entity : world.getEntities()) {
    if (dynamic_cast<Worker*>(entity.get())) {
      worker_entity = entity.get();
      break;
    }
  }
  ASSERT_NE(worker_entity, nullptr);
  auto* worker = dynamic_cast<Worker*>(worker_entity);

  auto& stone_cell = world.getMap().getCell(10, 10);
  stone_cell.setType(CellType::Stone);
  stone_cell.setPassable(false);
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 100;
  stone_cell.setResourceNode(node);

  auto gather_cmd = std::make_unique<GatherCommand>();
  gather_cmd->setWorkerId(worker->getId());
  gather_cmd->setTarget(10, 10);
  gather_cmd->setPlayerId(1);
  room->pushCommand(std::move(gather_cmd));
  room->tick();

  auto build_cmd = std::make_unique<BuildCommand>();
  build_cmd->setBuilderId(worker->getId());
  build_cmd->setBuildingType(BuildingType::Wall);
  build_cmd->setBuildPosition(5, 5);
  build_cmd->setPlayerId(1);
  room->pushCommand(std::move(build_cmd));
  room->tick();

  EXPECT_GE(world.getEntities().size(), 3);
  EXPECT_TRUE(worker->getCarriedStone() >= 0);
}

class MultiRoomTest : public TestFixture {};

TEST_F(MultiRoomTest, CreateMultipleRooms) {
  auto& manager = GameManager::instance();

  int room_a = manager.createRoom(2);
  int room_b = manager.createRoom(4);
  int room_c = manager.createRoom(3);

  EXPECT_GT(room_a, 0);
  EXPECT_GT(room_b, 0);
  EXPECT_GT(room_c, 0);

  GameRoom* ra = manager.getRoom(room_a);
  GameRoom* rb = manager.getRoom(room_b);
  GameRoom* rc = manager.getRoom(room_c);

  ASSERT_NE(ra, nullptr);
  ASSERT_NE(rb, nullptr);
  ASSERT_NE(rc, nullptr);

  ra->setTestMode(true);
  rb->setTestMode(true);
  rc->setTestMode(true);

  ra->start();
  rb->start();
  rc->start();

  EXPECT_TRUE(ra->isRunning());
  EXPECT_TRUE(rb->isRunning());
  EXPECT_TRUE(rc->isRunning());

  ra->addPlayer(Player(1, "A1", 0));
  rb->addPlayer(Player(2, "B1", 0));
  rc->addPlayer(Player(3, "C1", 0));

  EXPECT_EQ(ra->getPlayerCount(), 1);
  EXPECT_EQ(rb->getPlayerCount(), 1);
  EXPECT_EQ(rc->getPlayerCount(), 1);

  ra->getState().getWorld().initialize(10, 10);
  rb->getState().getWorld().initialize(20, 20);
  rc->getState().getWorld().initialize(30, 30);

  EXPECT_EQ(ra->getState().getWorld().getMap().getWidth(), 10);
  EXPECT_EQ(rb->getState().getWorld().getMap().getWidth(), 20);
  EXPECT_EQ(rc->getState().getWorld().getMap().getWidth(), 30);

  manager.removeRoom(room_a);
  manager.removeRoom(room_b);
  manager.removeRoom(room_c);
}

TEST_F(MultiRoomTest, IndependentCommandProcessing) {
  auto& manager = GameManager::instance();

  int room_a = manager.createRoom(2);
  int room_b = manager.createRoom(2);

  GameRoom* ra = manager.getRoom(room_a);
  GameRoom* rb = manager.getRoom(room_b);

  ra->setTestMode(true);
  rb->setTestMode(true);
  ra->start();
  rb->start();

  ra->getState().getWorld().initialize(10, 10);
  rb->getState().getWorld().initialize(20, 20);

  auto worker_a = std::make_shared<Worker>();
  worker_a->setPosition(5, 5);
  worker_a->setOwnerId(1);
  ra->getState().getWorld().addEntity(worker_a);

  auto worker_b = std::make_shared<Worker>();
  worker_b->setPosition(10, 10);
  worker_b->setOwnerId(1);
  rb->getState().getWorld().addEntity(worker_b);

  auto cmd_a = std::make_unique<MoveCommand>();
  cmd_a->setUnitId(worker_a->getId());
  cmd_a->setTarget(6, 6);
  cmd_a->setPlayerId(1);
  ra->pushCommand(std::move(cmd_a));

  auto cmd_b = std::make_unique<MoveCommand>();
  cmd_b->setUnitId(worker_b->getId());
  cmd_b->setTarget(11, 11);
  cmd_b->setPlayerId(1);
  rb->pushCommand(std::move(cmd_b));

  ra->tick();
  rb->tick();

  EXPECT_EQ(ra->getState().getTick(), 1);
  EXPECT_EQ(rb->getState().getTick(), 1);

  EXPECT_EQ(worker_a->getX(), 6);
  EXPECT_EQ(worker_a->getY(), 6);
  EXPECT_EQ(worker_b->getX(), 11);
  EXPECT_EQ(worker_b->getY(), 11);

  manager.removeRoom(room_a);
  manager.removeRoom(room_b);
}

class EdgeCasesTest : public TestFixture {};

TEST_F(EdgeCasesTest, CommandToNonExistentUnit) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);

  auto cmd = std::make_unique<MoveCommand>();
  cmd->setUnitId(999);
  cmd->setTarget(10, 10);
  cmd->setPlayerId(1);

  room->pushCommand(std::move(cmd));
  room->tick();

  EXPECT_EQ(room->getState().getWorld().getEntities().size(), 0);
}

TEST_F(EdgeCasesTest, RemoveNonExistentPlayer) {
  auto room = createTestRoom(1, 4);

  EXPECT_NO_THROW(room->removePlayer(999));
}

TEST_F(EdgeCasesTest, TickWithoutCommands) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);

  int initial_tick = room->getState().getTick();

  room->tick();

  EXPECT_EQ(room->getState().getTick(), initial_tick + 1);
}

TEST_F(EdgeCasesTest, RoomCleanupAfterFinish) {
  auto& manager = GameManager::instance();

  int room_id = manager.createRoom(2);
  GameRoom* room = manager.getRoom(room_id);

  room->setTestMode(true);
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

  EXPECT_TRUE(room->isFinished());

  manager.removeRoom(room_id);
  EXPECT_EQ(manager.getRoom(room_id), nullptr);
}

TEST_F(EdgeCasesTest, CommandWithInvalidTargetPosition) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  room->getState().getWorld().addEntity(worker);

  auto cmd = std::make_unique<MoveCommand>();
  cmd->setUnitId(worker->getId());
  cmd->setTarget(-1000, -1000);
  cmd->setPlayerId(1);

  room->pushCommand(std::move(cmd));
  room->tick();

  EXPECT_EQ(worker->getState(), UnitState::Idle);
}

TEST_F(EdgeCasesTest, MultipleCommandsSameTick) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(30, 20);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  room->getState().getWorld().addEntity(worker);

  for (int i = 0; i < 10; ++i) {
    auto cmd = std::make_unique<MoveCommand>();
    cmd->setUnitId(worker->getId());
    cmd->setTarget(5 + i, 5);
    cmd->setPlayerId(1);
    room->pushCommand(std::move(cmd));
  }

  room->tick();

  EXPECT_EQ(worker->getState(), UnitState::Moving);
}
