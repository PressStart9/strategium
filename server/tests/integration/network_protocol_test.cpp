#include <gtest/gtest.h>
#include "strategium/network/protocol.h"
#include "strategium/game/game_state.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/network/delta_state.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/gather_command.h"
#include "strategium/commands/dig_command.h"
#include "strategium/commands/cancel_command.h"

using namespace strategium;

class ProtocolNetworkTest : public ::testing::Test {
protected:
  void SetUp() override {}
  void TearDown() override {}
};

TEST_F(ProtocolNetworkTest, SerializeMoveCommand) {
  MoveCommand cmd;
  cmd.setId(1);
  cmd.setUnitId(42);
  cmd.setTarget(100, 200);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Move);
  
  std::string json = Protocol::serializeCommand(cmd);
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"move\""), std::string::npos);
  EXPECT_NE(json.find("\"unit_id\":42"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeAttackCommand) {
  AttackCommand cmd;
  cmd.setId(2);
  cmd.setAttackerId(10);
  cmd.setTargetId(20);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Attack);
  
  std::string json = Protocol::serializeCommand(cmd);
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"attack\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeBuildCommand) {
  BuildCommand cmd;
  cmd.setId(3);
  cmd.setBuilderId(5);
  cmd.setBuildingType(BuildingType::Wall);
  cmd.setBuildPosition(15, 25);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Build);
  
  std::string json = Protocol::serializeCommand(cmd);
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"build\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeProduceCommand) {
  ProduceCommand cmd;
  cmd.setId(4);
  cmd.setBuildingId(8);
  cmd.setUnitType(UnitType::Warrior);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Produce);
  
  std::string json = Protocol::serializeCommand(cmd);
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"produce\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, ParseMoveCommand) {
  std::string json = R"({"command":"move","unit_id":42,"x":100,"y":200})";
  
  auto cmd = Protocol::parseCommand(json);
  
  ASSERT_NE(cmd, nullptr);
  EXPECT_EQ(cmd->getTag(), CommandTag::Move);
}

TEST_F(ProtocolNetworkTest, ParseAttackCommand) {
  std::string json = R"({"command":"attack","attacker_id":10,"target_id":20})";
  
  auto cmd = Protocol::parseCommand(json);
  
  ASSERT_NE(cmd, nullptr);
  EXPECT_EQ(cmd->getTag(), CommandTag::Attack);
}

TEST_F(ProtocolNetworkTest, ParseBuildCommand) {
  std::string json = R"({"command":"build","builder_id":5,"building_type":1,"x":15,"y":25})";
  
  auto cmd = Protocol::parseCommand(json);
  
  ASSERT_NE(cmd, nullptr);
  EXPECT_EQ(cmd->getTag(), CommandTag::Build);
}

TEST_F(ProtocolNetworkTest, ParseProduceCommand) {
  std::string json = R"({"command":"produce","building_id":8,"unit_type":1})";
  
  auto cmd = Protocol::parseCommand(json);
  
  ASSERT_NE(cmd, nullptr);
  EXPECT_EQ(cmd->getTag(), CommandTag::Produce);
}

TEST_F(ProtocolNetworkTest, ParseInvalidJson) {
  std::string invalid_json = R"({"command":invalid})";
  
  auto cmd = Protocol::parseCommand(invalid_json);
  
  EXPECT_EQ(cmd, nullptr);
}

TEST_F(ProtocolNetworkTest, ParseUnknownCommand) {
  std::string json = R"({"command":"unknown","data":{}})";
  
  auto cmd = Protocol::parseCommand(json);
  
  EXPECT_EQ(cmd, nullptr);
}

TEST_F(ProtocolNetworkTest, SerializeGameState) {
  GameState state;
  state.setTick(100);
  
  Player player(1, "TestPlayer", 0xFF0000);
  Resources res;
  res.food = 100;
  res.stone = 50;
  player.setResources(res);
  state.addPlayer(player);
  
  World& world = state.getWorld();
  world.initialize(30, 20);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(10, 10);
  worker->setOwnerId(1);
  world.addEntity(worker);
  
  std::string json = Protocol::serializeGameState(state);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"tick\":100"), std::string::npos);
  EXPECT_NE(json.find("TestPlayer"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeGameStateWithMultipleEntities) {
  GameState state;
  state.setTick(50);
  
  for (int i = 0; i < 5; ++i) {
    Player player(i + 1, "Player" + std::to_string(i), 0xFF0000 + i);
    state.addPlayer(player);
  }
  
  World& world = state.getWorld();
  world.initialize(50, 50);
  
  for (int i = 0; i < 10; ++i) {
    auto worker = std::make_shared<Worker>();
    worker->setPosition(i, i);
    worker->setOwnerId(i % 5);
    world.addEntity(worker);
  }
  
  std::string json = Protocol::serializeGameState(state);
  
  EXPECT_FALSE(json.empty());
  EXPECT_GT(json.size(), 500);
}

TEST_F(ProtocolNetworkTest, SerializeDeltaState) {
  DeltaState delta;
  delta.setTick(100);
  delta.is_full_snapshot = false;
  
  EntityDelta entity_delta;
  entity_delta.id = 1;
  entity_delta.delta_type = EntityDeltaType::Added;
  entity_delta.entity_type = 1;
  entity_delta.x = 10;
  entity_delta.y = 20;
  entity_delta.health = 50;
  entity_delta.max_health = 50;
  delta.addEntityDelta(entity_delta);
  
  PlayerDelta player_delta;
  player_delta.id = 1;
  player_delta.status = 1;
  player_delta.resources_changed = true;
  player_delta.food = 100;
  player_delta.stone = 50;
  delta.addPlayerDelta(player_delta);
  
  std::string json = Protocol::serializeDeltaState(delta);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"tick\":100"), std::string::npos);
  EXPECT_NE(json.find("\"delta_type\":0"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeDeltaStateModified) {
  DeltaState delta;
  delta.setTick(101);
  delta.is_full_snapshot = false;
  
  EntityDelta entity_delta;
  entity_delta.id = 1;
  entity_delta.delta_type = EntityDeltaType::Modified;
  entity_delta.x = 11;
  entity_delta.y = 21;
  entity_delta.position_changed = true;
  delta.addEntityDelta(entity_delta);
  
  std::string json = Protocol::serializeDeltaState(delta);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"position_changed\":true"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializePlayer) {
  Player player(1, "NetworkPlayer", 0x00FF00);
  Resources res;
  res.food = 75;
  res.stone = 30;
  player.setResources(res);
  
  std::string json = Protocol::serializePlayer(player);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"id\":1"), std::string::npos);
  EXPECT_NE(json.find("NetworkPlayer"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeEntity) {
  auto worker = std::make_shared<Worker>();
  worker->setId(100);
  worker->setPosition(25, 35);
  worker->setOwnerId(1);
  
  std::string json = Protocol::serializeEntity(*worker);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"id\":100"), std::string::npos);
  EXPECT_NE(json.find("\"x\":25"), std::string::npos);
  EXPECT_NE(json.find("\"y\":35"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeMap) {
  Map map;
  map.generate(20, 15);
  
  std::string json = Protocol::serializeMap(map);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"width\":20"), std::string::npos);
  EXPECT_NE(json.find("\"height\":15"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, CreateResponse) {
  std::string json = Protocol::createResponse("game_started", "Game started successfully");
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"type\":\"game_started\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, CreateError) {
  std::string json = Protocol::createError("Invalid command format");
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"type\":\"error\""), std::string::npos);
  EXPECT_NE(json.find("Invalid command format"), std::string::npos);
}

TEST_F(ProtocolNetworkTest, CreateCommandAck) {
  std::string json = Protocol::createCommandAck();
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"type\":\"command_ack\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, CommandRoundTrip) {
  MoveCommand original;
  original.setId(5);
  original.setUnitId(99);
  original.setTarget(50, 60);
  original.setPlayerId(2);
  original.setTag(CommandTag::Move);
  
  std::string json = Protocol::serializeCommand(original);
  auto parsed = Protocol::parseCommand(json);
  
  ASSERT_NE(parsed, nullptr);
  EXPECT_EQ(parsed->getTag(), CommandTag::Move);
}

TEST_F(ProtocolNetworkTest, GameStateRoundTrip) {
  GameState original;
  original.setTick(200);
  
  Player player(1, "RoundTrip", 0x123456);
  original.addPlayer(player);
  
  World& world = original.getWorld();
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(5, 5);
  world.addEntity(worker);
  
  std::string json = Protocol::serializeGameState(original);
  
  rapidjson::Document doc;
  doc.Parse(json.c_str());
  
  EXPECT_FALSE(doc.HasParseError());
  EXPECT_TRUE(doc.HasMember("tick"));
  EXPECT_EQ(doc["tick"].GetInt(), 200);
}

TEST_F(ProtocolNetworkTest, LargeGameState) {
  GameState state;
  state.setTick(1000);
  
  for (int i = 0; i < 20; ++i) {
    Player player(i + 1, "Player" + std::to_string(i), 0xFF0000 + i);
    state.addPlayer(player);
  }
  
  World& world = state.getWorld();
  world.initialize(100, 100);
  
  for (int i = 0; i < 50; ++i) {
    auto worker = std::make_shared<Worker>();
    worker->setPosition(i % 10, i / 10);
    worker->setOwnerId(i % 20);
    world.addEntity(worker);
  }
  
  std::string json = Protocol::serializeGameState(state);
  
  EXPECT_FALSE(json.empty());
  EXPECT_GT(json.size(), 1000);
  
  rapidjson::Document doc;
  doc.Parse(json.c_str());
  
  EXPECT_FALSE(doc.HasParseError());
}

TEST_F(ProtocolNetworkTest, EmptyGameState) {
  GameState state;
  state.setTick(0);
  
  std::string json = Protocol::serializeGameState(state);
  
  EXPECT_FALSE(json.empty());
  
  rapidjson::Document doc;
  doc.Parse(json.c_str());
  
  EXPECT_FALSE(doc.HasParseError());
  EXPECT_TRUE(doc.HasMember("tick"));
}

TEST_F(ProtocolNetworkTest, DeltaStateEmpty) {
  DeltaState delta;
  delta.setTick(50);
  delta.is_full_snapshot = true;
  
  std::string json = Protocol::serializeDeltaState(delta);
  
  EXPECT_FALSE(json.empty());
  
  rapidjson::Document doc;
  doc.Parse(json.c_str());
  
  EXPECT_FALSE(doc.HasParseError());
  EXPECT_TRUE(doc.HasMember("is_full_snapshot"));
}

TEST_F(ProtocolNetworkTest, SerializeGatherCommand) {
  GatherCommand cmd;
  cmd.setId(10);
  cmd.setWorkerId(15);
  cmd.setTarget(30, 40);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Gather);
  
  std::string json = Protocol::serializeCommand(cmd);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"gather\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeDigCommand) {
  DigCommand cmd;
  cmd.setId(11);
  cmd.setWorkerId(16);
  cmd.setTarget(35, 45);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Dig);
  
  std::string json = Protocol::serializeCommand(cmd);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"dig\""), std::string::npos);
}

TEST_F(ProtocolNetworkTest, SerializeCancelCommand) {
  CancelCommand cmd;
  cmd.setId(12);
  cmd.setCommandIdToCancel(99);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Cancel);
  
  std::string json = Protocol::serializeCommand(cmd);
  
  EXPECT_FALSE(json.empty());
  EXPECT_NE(json.find("\"command\":\"cancel\""), std::string::npos);
}
