#include <gtest/gtest.h>
#include "strategium/game/game_state.h"
#include "strategium/game/game_room.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"

using namespace strategium;

TEST(GameStateTest, DefaultState) {
  GameState state;

  EXPECT_EQ(state.getTick(), 0);
  EXPECT_EQ(state.getPlayers().size(), 0);
  EXPECT_EQ(state.getWorld().getMap().getWidth(), 0);
}

TEST(GameStateTest, TickProgression) {
  GameState state;
  
  state.setTick(5);
  EXPECT_EQ(state.getTick(), 5);
  
  state.setTick(100);
  EXPECT_EQ(state.getTick(), 100);
}

TEST(GameStateTest, PlayerManagement) {
  GameState state;
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  
  state.addPlayer(player1);
  state.addPlayer(player2);
  
  EXPECT_EQ(state.getPlayers().size(), 2);
  
  Player* found = state.getPlayer(1);
  EXPECT_NE(found, nullptr);
  EXPECT_EQ(found->getName(), "Player1");
  
  EXPECT_EQ(state.getPlayer(999), nullptr);
}

TEST(GameStateTest, GetPlayerConst) {
  GameState state;
  Player player(1, "Player1", 0xFF0000);
  state.addPlayer(player);
  
  const GameState& const_state = state;
  const Player* found = const_state.getPlayer(1);
  EXPECT_NE(found, nullptr);
  EXPECT_EQ(found->getName(), "Player1");
}

TEST(GameStateTest, ActivePlayerCount) {
  GameState state;
  
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  Player player3(3, "Player3", 0x0000FF);
  
  state.addPlayer(player1);
  state.addPlayer(player2);
  state.addPlayer(player3);
  
  EXPECT_EQ(state.getActivePlayerCount(), 3);
  
  Player* p2 = state.getPlayer(2);
  p2->setStatus(PlayerStatus::Defeated);
  
  EXPECT_EQ(state.getActivePlayerCount(), 2);
  
  Player* p3 = state.getPlayer(3);
  p3->setStatus(PlayerStatus::Defeated);
  
  EXPECT_EQ(state.getActivePlayerCount(), 1);
}

TEST(GameStateTest, WorldAccess) {
  GameState state;
  
  World& world = state.getWorld();
  world.initialize(30, 20);
  
  EXPECT_EQ(world.getMap().getWidth(), 30);
  EXPECT_EQ(world.getMap().getHeight(), 20);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(10, 10);
  world.addEntity(worker);
  
  EXPECT_EQ(world.getEntities().size(), 1);
}

TEST(GameRoomTest, Constructor) {
  GameRoom room(1, 4);

  EXPECT_EQ(room.getId(), 1);
  EXPECT_EQ(room.getMaxPlayers(), 4);
  EXPECT_EQ(room.getPlayerCount(), 0);
  EXPECT_FALSE(room.isFull());
  EXPECT_FALSE(room.isRunning());
  EXPECT_FALSE(room.isFinished());
}

TEST(GameRoomTest, AddPlayer) {
  GameRoom room(1, 4);
  
  for (int i = 0; i < 4; ++i) {
    Player player(i, "Player" + std::to_string(i), 0);
    room.addPlayer(player);
  }

  EXPECT_EQ(room.getPlayerCount(), 4);
  EXPECT_TRUE(room.isFull());
}

TEST(GameRoomTest, RemovePlayerSetsDisconnected) {
  GameRoom room(1, 4);
  Player player(1, "Player1", 0xFF0000);
  room.addPlayer(player);

  room.removePlayer(1);

  const Player* found = room.getState().getPlayer(1);
  EXPECT_NE(found, nullptr);
  EXPECT_EQ(found->getStatus(), PlayerStatus::Disconnected);
}

TEST(GameRoomTest, RemoveNonExistentPlayer) {
  GameRoom room(1, 4);
  EXPECT_NO_THROW(room.removePlayer(999));
}

TEST(GameRoomTest, StartInitializesMap) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  
  Player player(1, "Player1", 0xFF0000);
  room.addPlayer(player);

  room.start();

  EXPECT_TRUE(room.isRunning());
  EXPECT_FALSE(room.isFinished());
  EXPECT_GT(room.getState().getWorld().getMap().getWidth(), 0);
}

TEST(GameRoomTest, StopHaltsGame) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();
  
  room.stop();

  EXPECT_FALSE(room.isRunning());
  EXPECT_TRUE(room.isFinished());
}

TEST(GameRoomTest, TickIncrementsTick) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  int initial_tick = room.getState().getTick();
  room.tick();

  EXPECT_EQ(room.getState().getTick(), initial_tick + 1);
}

TEST(GameRoomTest, MultipleTicks) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  
  Player player(1, "Player1", 0xFF0000);
  room.addPlayer(player);
  
  room.start();

  for (int i = 0; i < 10; ++i) {
    room.tick();
  }

  EXPECT_EQ(room.getState().getTick(), 10);
}

TEST(GameRoomTest, TickNotRunning) {
  GameRoom room(1, 4);

  int initial_tick = room.getState().getTick();
  room.tick();

  EXPECT_EQ(room.getState().getTick(), initial_tick);
}

TEST(GameRoomTest, PushCommand) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  auto command = std::make_unique<MoveCommand>();
  command->setUnitId(1);
  command->setTarget(5, 5);

  EXPECT_NO_THROW(room.pushCommand(std::move(command)));
}

TEST(GameRoomTest, CommandProcessedOnTick) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(30, 20);

  Player player(1, "Player1", 0xFF0000);
  room.getState().addPlayer(player);

  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(5, 5);
  world.addEntity(worker);

  Player* p = room.getState().getPlayer(1);
  if (p) {
    p->addEntityId(worker->getId());
  }

  for (int x = 5; x <= 10; ++x) {
    for (int y = 5; y <= 10; ++y) {
      auto& cell = world.getMap().getCell(x, y);
      cell.setType(CellType::Surface);
      cell.setPassable(true);
      cell.clearResourceNode();
      cell.setObjectId(0);
    }
  }

  uint64_t worker_id = worker->getId();

  auto cmd = std::make_unique<MoveCommand>();
  cmd->setUnitId(worker_id);
  cmd->setTarget(10, 10);
  cmd->setPlayerId(1);

  room.pushCommand(std::move(cmd));
  room.tick();

  EXPECT_EQ(worker->getState(), UnitState::Moving);
  EXPECT_EQ(worker->getTargetX(), 10);
  EXPECT_EQ(worker->getTargetY(), 10);
}

TEST(GameRoomTest, VictoryCondition_NoPlayers) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  room.tick();

  EXPECT_TRUE(room.isFinished());
  EXPECT_FALSE(room.isRunning());
}

TEST(GameRoomTest, VictoryCondition_OnePlayerWins) {
  GameRoom room(1, 4);
  room.setTestMode(true);

  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room.addPlayer(player1);
  room.addPlayer(player2);
  room.start();

  Player* p2 = room.getState().getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);

  room.tick();

  EXPECT_TRUE(room.isFinished());
}

TEST(GameRoomTest, VictoryCondition_LastStandingWins) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(30, 20);

  auto hall1 = std::make_shared<MainHall>();
  hall1->setOwnerId(1);
  hall1->setPosition(0, 0);
  world.addEntity(hall1);

  auto hall2 = std::make_shared<MainHall>();
  hall2->setOwnerId(2);
  hall2->setPosition(25, 25);
  world.addEntity(hall2);

  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room.getState().addPlayer(player1);
  room.getState().addPlayer(player2);

  for (int i = 0; i < 5; ++i) {
    room.tick();
  }

  EXPECT_FALSE(room.isFinished());

  hall2->setHealth(0);
  Player* p2 = room.getState().getPlayer(2);
  if (p2) {
    p2->setStatus(PlayerStatus::Defeated);
  }

  room.tick();

  EXPECT_TRUE(room.isFinished());
}

TEST(GameRoomTest, VictoryCondition_AllMainHallsDestroyed) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(30, 20);

  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room.getState().addPlayer(player1);
  room.getState().addPlayer(player2);

  auto hall1 = std::make_shared<MainHall>();
  hall1->setOwnerId(1);
  hall1->setPosition(0, 0);
  hall1->setHealth(100);
  world.addEntity(hall1);

  auto hall2 = std::make_shared<MainHall>();
  hall2->setOwnerId(2);
  hall2->setPosition(25, 25);
  hall2->setHealth(100);
  world.addEntity(hall2);

  hall1->setHealth(0);
  hall2->setHealth(0);
  
  Player* p1 = room.getState().getPlayer(1);
  Player* p2 = room.getState().getPlayer(2);
  if (p1) p1->setStatus(PlayerStatus::Defeated);
  if (p2) p2->setStatus(PlayerStatus::Defeated);

  room.tick();

  EXPECT_TRUE(room.isFinished());
}

TEST(GameRoomTest, VictoryCondition_MultipleActivePlayersContinues) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(30, 20);

  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  Player player3(3, "Player3", 0x0000FF);
  room.getState().addPlayer(player1);
  room.getState().addPlayer(player2);
  room.getState().addPlayer(player3);

  auto hall1 = std::make_shared<MainHall>();
  hall1->setOwnerId(1);
  world.addEntity(hall1);

  auto hall2 = std::make_shared<MainHall>();
  hall2->setOwnerId(2);
  world.addEntity(hall2);

  auto hall3 = std::make_shared<MainHall>();
  hall3->setOwnerId(3);
  world.addEntity(hall3);

  Player* p2 = room.getState().getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);

  room.tick();

  EXPECT_FALSE(room.isFinished());
  EXPECT_TRUE(room.isRunning());
}

TEST(GameRoomTest, StateCallbackCalledOnTick) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  
  bool callback_called = false;
  room.setStateCallback([&callback_called](const GameState&) {
    callback_called = true;
  });

  room.start();
  room.tick();

  EXPECT_TRUE(callback_called);
}

TEST(GameRoomTest, DeltaCallbackCalledOnTick) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.setEnableDeltas(true);
  room.start();
  room.getState().getWorld().initialize(10, 10);

  Player player(1, "Player1", 0xFF0000);
  room.getState().addPlayer(player);

  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(5, 5);
  room.getState().getWorld().addEntity(worker);
  
  Player* p = room.getState().getPlayer(1);
  if (p) {
    p->addEntityId(worker->getId());
  }

  bool callback_called = false;
  room.setDeltaCallback([&callback_called](const DeltaState&) {
    callback_called = true;
  });

  room.tick();

  EXPECT_TRUE(callback_called);
}

TEST(GameRoomTest, MaxPlayersOne) {
  GameRoom room(1, 1);
  Player player(1, "Player1", 0);
  room.addPlayer(player);

  EXPECT_TRUE(room.isFull());
}

TEST(GameRoomTest, MaxPlayersLarge) {
  GameRoom room(1, 100);

  for (int i = 0; i < 99; ++i) {
    Player player(i, "Player" + std::to_string(i), 0);
    room.addPlayer(player);
  }

  EXPECT_FALSE(room.isFull());

  Player player(99, "Player99", 0);
  room.addPlayer(player);

  EXPECT_TRUE(room.isFull());
}

TEST(GameRoomTest, PlayersHaveUniqueIds) {
  GameRoom room(1, 4);
  
  for (int i = 0; i < 4; ++i) {
    Player player(i, "Player" + std::to_string(i), 0);
    room.addPlayer(player);
  }
  
  for (int i = 0; i < 4; ++i) {
    EXPECT_NE(room.getState().getPlayer(i), nullptr);
  }
}

TEST(GameRoomTest, EntityAddedToWorld) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(10, 10);

  auto worker = std::make_shared<Worker>();
  worker->setPosition(5, 5);
  world.addEntity(worker);

  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(worker->getX(), 5);
  EXPECT_EQ(worker->getY(), 5);
}

TEST(GameRoomTest, UnitMovesAfterTick) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(10, 10);

  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(0, 0);
  worker->setState(UnitState::Moving);
  worker->setPath({{1, 0}, {2, 0}});
  world.addEntity(worker);

  room.tick();

  EXPECT_EQ(worker->getX(), 1);
  EXPECT_EQ(worker->getY(), 0);
}

TEST(GameRoomTest, ProductionCooldown) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  World& world = room.getState().getWorld();
  world.initialize(30, 20);

  auto hall = std::make_shared<MainHall>();
  hall->setOwnerId(1);
  hall->setPosition(5, 5);
  world.addEntity(hall);

  Player player(1, "Player1", 0xFF0000);
  Resources res;
  res.food = 200;
  res.stone = 200;
  player.setResources(res);
  room.getState().addPlayer(player);

  EXPECT_FALSE(hall->canProduce());

  for (int i = 0; i < 10; ++i) {
    hall->update(i);
  }

  EXPECT_TRUE(hall->canProduce());

  auto cmd = std::make_unique<ProduceCommand>();
  cmd->setBuildingId(hall->getId());
  cmd->setUnitType(UnitType::Worker);
  cmd->setPlayerId(1);
  room.pushCommand(std::move(cmd));
  room.tick();

  EXPECT_FALSE(hall->canProduce());
}
