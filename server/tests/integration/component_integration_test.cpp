#include <gtest/gtest.h>
#include "test_helpers.h"
#include "strategium/game/game_manager.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/gather_command.h"
#include "strategium/commands/dig_command.h"
#include "strategium/commands/cancel_command.h"
#include "strategium/network/protocol.h"

using namespace strategium;
using namespace strategium::test;

class GameManagerTest : public TestFixture {};

TEST_F(GameManagerTest, CreateAndRemoveRoom) {
  auto& manager = GameManager::instance();

  int room_id = manager.createRoom(4);
  EXPECT_GT(room_id, 0);

  GameRoom* room = manager.getRoom(room_id);
  EXPECT_NE(room, nullptr);
  EXPECT_EQ(room->getMaxPlayers(), 4);
  EXPECT_FALSE(room->isFull());
  EXPECT_FALSE(room->isRunning());

  manager.removeRoom(room_id);
  EXPECT_EQ(manager.getRoom(room_id), nullptr);
}

TEST_F(GameManagerTest, AddPlayersToRoom) {
  auto& manager = GameManager::instance();
  int room_id = manager.createRoom(4);
  GameRoom* room = manager.getRoom(room_id);

  for (int i = 0; i < 3; ++i) {
    Player player(i + 1, "Player" + std::to_string(i), 0);
    room->addPlayer(player);
  }

  EXPECT_EQ(room->getPlayerCount(), 3);
  EXPECT_FALSE(room->isFull());

  Player player4(4, "Player4", 0);
  room->addPlayer(player4);

  EXPECT_EQ(room->getPlayerCount(), 4);
  EXPECT_TRUE(room->isFull());

  manager.removeRoom(room_id);
}

TEST_F(GameManagerTest, StartAndStopRoom) {
  auto& manager = GameManager::instance();
  int room_id = manager.createRoom(4);
  GameRoom* room = manager.getRoom(room_id);

  room->setTestMode(true);
  room->start();
  EXPECT_TRUE(room->isRunning());
  EXPECT_FALSE(room->isFinished());

  room->stop();
  EXPECT_FALSE(room->isRunning());
  EXPECT_TRUE(room->isFinished());

  manager.removeRoom(room_id);
}

TEST_F(GameManagerTest, MultipleRoomsIndependence) {
  auto& manager = GameManager::instance();

  int room_a = manager.createRoom(2);
  int room_b = manager.createRoom(4);
  int room_c = manager.createRoom(3);

  EXPECT_NE(room_a, room_b);
  EXPECT_NE(room_b, room_c);
  EXPECT_NE(room_a, room_c);

  GameRoom* ra = manager.getRoom(room_a);
  GameRoom* rb = manager.getRoom(room_b);
  GameRoom* rc = manager.getRoom(room_c);

  EXPECT_NE(ra, nullptr);
  EXPECT_NE(rb, nullptr);
  EXPECT_NE(rc, nullptr);

  ra->addPlayer(Player(1, "A1", 0));
  ra->addPlayer(Player(2, "A2", 0));

  rb->addPlayer(Player(3, "B1", 0));

  EXPECT_TRUE(ra->isFull());
  EXPECT_FALSE(rb->isFull());
  EXPECT_FALSE(rc->isFull());

  manager.removeRoom(room_a);
  manager.removeRoom(room_b);
  manager.removeRoom(room_c);
}

TEST_F(GameManagerTest, GetAvailableRoomId) {
  auto& manager = GameManager::instance();
  
  int room_id = manager.createRoom(4);
  GameRoom* room = manager.getRoom(room_id);
  
  int available = manager.getAvailableRoomId();
  EXPECT_EQ(available, room_id);
  
  room->addPlayer(Player(1, "P1", 0));
  room->addPlayer(Player(2, "P2", 0));
  room->setTestMode(true);
  room->start();
  
  available = manager.getAvailableRoomId();
  EXPECT_NE(available, room_id);
  
  manager.removeRoom(room_id);
}

TEST_F(GameManagerTest, GetActiveRoomIds) {
  auto& manager = GameManager::instance();
  
  int room1 = manager.createRoom(4);
  int room2 = manager.createRoom(4);
  
  GameRoom* r1 = manager.getRoom(room1);
  GameRoom* r2 = manager.getRoom(room2);
  
  r1->setTestMode(true);
  r2->setTestMode(true);
  
  auto active = manager.getActiveRoomIds();
  EXPECT_EQ(active.size(), 0);
  
  r1->start();
  active = manager.getActiveRoomIds();
  EXPECT_EQ(active.size(), 1);
  EXPECT_EQ(active[0], room1);
  
  r2->start();
  active = manager.getActiveRoomIds();
  EXPECT_EQ(active.size(), 2);
  
  manager.removeRoom(room1);
  manager.removeRoom(room2);
}

class CommandQueueTest : public TestFixture {};

TEST_F(CommandQueueTest, CommandProcessing) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  Player player(1, "Player1", 0xFF0000);
  room->getState().addPlayer(player);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);

  Player* p = room->getState().getPlayer(1);
  if (p) {
    p->addEntityId(worker->getId());
  }

    for (int x = 5; x <= 15; ++x) {
    for (int y = 5; y <= 15; ++y) {
      auto& cell = world.getMap().getCell(x, y);
      cell.setType(CellType::Surface);
      cell.setPassable(true);
      cell.clearResourceNode();
      cell.setObjectId(0);
    }
  }

  room->pushCommand(createMoveCommand(worker->getId(), 15, 15));
  room->tick();

  EXPECT_TRUE(stateCallbackCalled());
    auto* unit_in_world = dynamic_cast<Unit*>(world.getEntity(worker->getId()));
  EXPECT_NE(unit_in_world, nullptr);
  EXPECT_EQ(unit_in_world->getState(), UnitState::Moving);
}

TEST_F(CommandQueueTest, CommandExecutionChangesState) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  Player player(1, "Player1", 0xFF0000);
  room->getState().addPlayer(player);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);
  uint64_t worker_id = worker->getId();

  Player* p = room->getState().getPlayer(1);
  if (p) {
    p->addEntityId(worker_id);
  }

    for (int x = 5; x <= 15; ++x) {
    for (int y = 5; y <= 15; ++y) {
      auto& cell = world.getMap().getCell(x, y);
      cell.setType(CellType::Surface);
      cell.setPassable(true);
      cell.clearResourceNode();
      cell.setObjectId(0);
    }
  }

  resetCallbacks();
  room->pushCommand(createMoveCommand(worker_id, 15, 15));
  room->tick();

  EXPECT_TRUE(stateCallbackCalled());
    auto* unit_in_world = dynamic_cast<Unit*>(world.getEntity(worker_id));
  EXPECT_NE(unit_in_world, nullptr);
  EXPECT_EQ(unit_in_world->getState(), UnitState::Moving);
}

TEST_F(CommandQueueTest, MultipleCommandsProcessedInOrder) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(30, 20);

  Player player(1, "Player1", 0xFF0000);
  room->getState().addPlayer(player);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);

  Player* p = room->getState().getPlayer(1);
  if (p) {
    p->addEntityId(worker->getId());
  }

    for (int x = 5; x <= 15; ++x) {
    for (int y = 5; y <= 15; ++y) {
      auto& cell = world.getMap().getCell(x, y);
      cell.setType(CellType::Surface);
      cell.setPassable(true);
      cell.clearResourceNode();
      cell.setObjectId(0);
    }
  }

  room->pushCommand(createMoveCommand(worker->getId(), 15, 15));
  room->tick();

    auto* unit_in_world = dynamic_cast<Unit*>(world.getEntity(worker->getId()));
  EXPECT_NE(unit_in_world, nullptr);
  EXPECT_EQ(unit_in_world->getState(), UnitState::Moving);

  room->tick();

  EXPECT_GE(unit_in_world->getX(), 5);
  EXPECT_GE(unit_in_world->getY(), 5);
}

class DeltaStateTest : public TestFixture {};

TEST_F(DeltaStateTest, StateCallbackCalledOnTick) {
  auto room = createTestRoom(1, 4);
  room->start();
  room->getState().getWorld().initialize(10, 10);

  resetCallbacks();
  room->tick();

  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(DeltaStateTest, EntityAddedInWorld) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(10, 10);

  auto worker = createWorker(5, 5);
  world.addEntity(worker);

  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(worker->getX(), 5);
  EXPECT_EQ(worker->getY(), 5);
}

TEST_F(DeltaStateTest, EntityMovedAfterCommand) {
  auto room = createTestRoom(1, 4);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(10, 10);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);

  room->pushCommand(createMoveCommand(worker->getId(), 6, 6));
  room->tick();

  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(DeltaStateTest, DeltaContainsEntityChanges) {
  auto room = createTestRoom(1, 4);
  room->setEnableDeltas(true);
  room->start();

  World& world = room->getState().getWorld();
  world.initialize(10, 10);

  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);

  resetCallbacks();
  
  auto cmd = createMoveCommand(worker->getId(), 6, 6);
  cmd->setGameState(&room->getState());
  cmd->setPlayerId(1);
  room->pushCommand(std::move(cmd));
  room->tick();

  EXPECT_TRUE(deltaCallbackCalled());
}

class ProtocolCommandTest : public TestFixture {};
class ProtocolGameStateTest : public TestFixture {};

TEST_F(ProtocolCommandTest, MoveCommandRoundTrip) {
  MoveCommand original;
  original.setUnitId(42);
  original.setTarget(100, 200);
  original.setPlayerId(1);
  original.setTag(CommandTag::Move);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Move);
}

TEST_F(ProtocolCommandTest, AttackCommandRoundTrip) {
  AttackCommand original;
  original.setAttackerId(1);
  original.setTargetId(2);
  original.setPlayerId(1);
  original.setTag(CommandTag::Attack);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Attack);
}

TEST_F(ProtocolCommandTest, BuildCommandRoundTrip) {
  BuildCommand original;
  original.setBuilderId(1);
  original.setBuildingType(BuildingType::Wall);
  original.setBuildPosition(10, 20);
  original.setPlayerId(1);
  original.setTag(CommandTag::Build);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Build);
}

TEST_F(ProtocolCommandTest, ProduceCommandRoundTrip) {
  ProduceCommand original;
  original.setBuildingId(1);
  original.setUnitType(UnitType::Worker);
  original.setPlayerId(1);
  original.setTag(CommandTag::Produce);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Produce);
}

TEST_F(ProtocolCommandTest, GatherCommandRoundTrip) {
  GatherCommand original;
  original.setWorkerId(1);
  original.setTarget(50, 60);
  original.setPlayerId(1);
  original.setTag(CommandTag::Gather);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Gather);
}

TEST_F(ProtocolCommandTest, DigCommandRoundTrip) {
  DigCommand original;
  original.setWorkerId(1);
  original.setTarget(30, 40);
  original.setPlayerId(1);
  original.setTag(CommandTag::Dig);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Dig);
}

TEST_F(ProtocolCommandTest, CancelCommandRoundTrip) {
  CancelCommand original;
  original.setCommandIdToCancel(99);
  original.setPlayerId(1);
  original.setTag(CommandTag::Cancel);

  std::string json = Protocol::serializeCommand(original);
  EXPECT_FALSE(json.empty());

  auto parsed = Protocol::parseCommand(json);
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Cancel);
}
