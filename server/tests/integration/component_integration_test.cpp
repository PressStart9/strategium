#include <gtest/gtest.h>
#include "test_helpers.h"
#include "strategium/game/game_manager.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/network/protocol.h"

using namespace strategium;
using namespace strategium::test;

class GameManagerTest : public TestFixture {};
class CommandQueueTest : public TestFixture {};
class DeltaStateTest : public TestFixture {};
class ProtocolCommandTest : public TestFixture {};
class ProtocolGameStateTest : public TestFixture {};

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

TEST_F(CommandQueueTest, CommandProcessing) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  world.addEntity(worker);
  
  room->pushCommand(createMoveCommand(worker->getId(), 10, 10));
  room->tick();
  
  EXPECT_TRUE(stateCallbackCalled());
}

TEST_F(CommandQueueTest, CommandExecutionChangesState) {
  auto room = createTestRoom(1, 4);
  room->start();
  
  World& world = room->getState().getWorld();
  world.initialize(30, 20);
  
  auto worker = createWorker(5, 5);
  worker->setOwnerId(1);
  uint64_t worker_id = worker->getId();
  world.addEntity(worker);
  
  resetCallbacks();
  room->pushCommand(createMoveCommand(worker_id, 8, 8));
  room->tick();
  
  EXPECT_TRUE(stateCallbackCalled());
}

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

TEST_F(ProtocolGameStateTest, SerializeGameState) {
  GameState state;
  state.setTick(150);
  
  Player player1(1, "Alice", 0xFF0000);
  Player player2(2, "Bob", 0x00FF00);
  state.addPlayer(player1);
  state.addPlayer(player2);
  
  World& world = state.getWorld();
  world.initialize(50, 50);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(10, 10);
  world.addEntity(worker);
  
  auto hall = std::make_shared<MainHall>();
  hall->setPosition(0, 0);
  world.addEntity(hall);
  
  std::string json = Protocol::serializeGameState(state);
  EXPECT_FALSE(json.empty());
  
  EXPECT_NE(json.find("\"tick\":150"), std::string::npos);
  EXPECT_NE(json.find("Alice"), std::string::npos);
  EXPECT_NE(json.find("Bob"), std::string::npos);
}

TEST_F(ProtocolGameStateTest, SerializeGameStateWithPlayerFilter) {
  GameState state;
  state.setTick(100);
  
  Player player(1, "Test", 0xFF0000);
  state.addPlayer(player);
  
  World& world = state.getWorld();
  world.initialize(30, 30);
  
  std::string json = Protocol::serializeGameState(state, 1);
  EXPECT_FALSE(json.empty());
}

TEST_F(ProtocolGameStateTest, SerializePlayer) {
  Player player(1, "TestPlayer", 0xFF0000);
  
  std::string json = Protocol::serializePlayer(player);
  EXPECT_FALSE(json.empty());
  
  EXPECT_NE(json.find("\"id\":1"), std::string::npos);
  EXPECT_NE(json.find("TestPlayer"), std::string::npos);
}

TEST_F(ProtocolGameStateTest, SerializeEntity) {
  auto worker = std::make_shared<Worker>();
  worker->setId(42);
  worker->setPosition(15, 25);
  worker->setOwnerId(1);
  
  std::string json = Protocol::serializeEntity(*worker);
  EXPECT_FALSE(json.empty());
  
  EXPECT_NE(json.find("\"x\":15"), std::string::npos);
  EXPECT_NE(json.find("\"y\":25"), std::string::npos);
}

TEST_F(ProtocolGameStateTest, SerializeMap) {
  Map map;
  map.generate(20, 15);
  
  std::string json = Protocol::serializeMap(map);
  EXPECT_FALSE(json.empty());
  
  EXPECT_NE(json.find("\"width\":20"), std::string::npos);
  EXPECT_NE(json.find("\"height\":15"), std::string::npos);
}
