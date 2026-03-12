#include <gtest/gtest.h>
#include "strategium/game/game_state.h"
#include "strategium/game/game_room.h"
#include "strategium/commands/move_command.h"

using namespace strategium;

TEST(GameStateTest, DefaultConstructor) {
  GameState state;
  
  EXPECT_EQ(state.getTick(), 0);
  EXPECT_EQ(state.getPlayers().size(), 0);
}

TEST(GameStateTest, SetTick) {
  GameState state;
  state.setTick(5);
  
  EXPECT_EQ(state.getTick(), 5);
}

TEST(GameStateTest, AddPlayer) {
  GameState state;
  Player player(1, "Player1", 0xFF0000);
  
  state.addPlayer(player);
  
  EXPECT_EQ(state.getPlayers().size(), 1);
  EXPECT_EQ(state.getPlayer(1)->getId(), 1);
}

TEST(GameStateTest, AddMultiplePlayers) {
  GameState state;
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  Player player3(3, "Player3", 0x0000FF);
  
  state.addPlayer(player1);
  state.addPlayer(player2);
  state.addPlayer(player3);
  
  EXPECT_EQ(state.getPlayers().size(), 3);
}

TEST(GameStateTest, GetPlayer) {
  GameState state;
  Player player(1, "Player1", 0xFF0000);
  state.addPlayer(player);
  
  Player* found = state.getPlayer(1);
  EXPECT_NE(found, nullptr);
  EXPECT_EQ(found->getName(), "Player1");
}

TEST(GameStateTest, GetNonExistentPlayer) {
  GameState state;
  Player player(1, "Player1", 0xFF0000);
  state.addPlayer(player);
  
  Player* found = state.getPlayer(999);
  EXPECT_EQ(found, nullptr);
}

TEST(GameStateTest, GetPlayerConst) {
  GameState state;
  Player player(1, "Player1", 0xFF0000);
  state.addPlayer(player);
  
  const GameState& const_state = state;
  const Player* found = const_state.getPlayer(1);
  EXPECT_NE(found, nullptr);
}

TEST(GameStateTest, GetActivePlayerCount) {
  GameState state;
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  Player player3(3, "Player3", 0x0000FF);
  
  state.addPlayer(player1);
  state.addPlayer(player2);
  state.addPlayer(player3);
  
  EXPECT_EQ(state.getActivePlayerCount(), 3);
}

TEST(GameStateTest, GetActivePlayerCountWithDefeated) {
  GameState state;
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  
  state.addPlayer(player1);
  state.addPlayer(player2);
  
  Player* p2 = state.getPlayer(2);
  ASSERT_NE(p2, nullptr);
  p2->setStatus(PlayerStatus::Defeated);
  
  EXPECT_EQ(state.getActivePlayerCount(), 1);
}

TEST(GameStateTest, GetActivePlayerCountAllDefeated) {
  GameState state;
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  
  state.addPlayer(player1);
  state.addPlayer(player2);
  
  Player* p1 = state.getPlayer(1);
  Player* p2 = state.getPlayer(2);
  ASSERT_NE(p1, nullptr);
  ASSERT_NE(p2, nullptr);
  p1->setStatus(PlayerStatus::Defeated);
  p2->setStatus(PlayerStatus::Defeated);
  
  EXPECT_EQ(state.getActivePlayerCount(), 0);
}

TEST(GameStateTest, GetActivePlayerCountEmpty) {
  GameState state;
  EXPECT_EQ(state.getActivePlayerCount(), 0);
}

TEST(GameStateTest, WorldAccess) {
  GameState state;
  World& world = state.getWorld();
  world.initialize(10, 10);
  
  EXPECT_EQ(world.getMap().getWidth(), 10);
  EXPECT_EQ(world.getMap().getHeight(), 10);
}

TEST(GameStateTest, WorldAccessConst) {
  GameState state;
  state.getWorld().initialize(10, 10);
  
  const GameState& const_state = state;
  const World& world = const_state.getWorld();
  
  EXPECT_EQ(world.getMap().getWidth(), 10);
  EXPECT_EQ(world.getMap().getHeight(), 10);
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
  Player player(1, "Player1", 0xFF0000);
  
  room.addPlayer(player);
  
  EXPECT_EQ(room.getPlayerCount(), 1);
}

TEST(GameRoomTest, AddMultiplePlayers) {
  GameRoom room(1, 4);
  
  for (int i = 0; i < 4; ++i) {
    Player player(i, "Player" + std::to_string(i), 0);
    room.addPlayer(player);
  }
  
  EXPECT_EQ(room.getPlayerCount(), 4);
  EXPECT_TRUE(room.isFull());
}

TEST(GameRoomTest, RemovePlayer) {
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
  room.removePlayer(999);
}

TEST(GameRoomTest, Start) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  Player player(1, "Player1", 0xFF0000);
  room.addPlayer(player);

  room.start();

  EXPECT_TRUE(room.isRunning());
  EXPECT_FALSE(room.isFinished());
  EXPECT_GT(room.getState().getWorld().getMap().getWidth(), 0);
}

TEST(GameRoomTest, Stop) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();
  room.stop();

  EXPECT_FALSE(room.isRunning());
  EXPECT_TRUE(room.isFinished());
}

TEST(GameRoomTest, Tick) {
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
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  room.addPlayer(player1);
  room.addPlayer(player2);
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

  room.pushCommand(std::move(command));
}

TEST(GameRoomTest, VictoryConditionOnePlayer) {
  GameRoom room(1, 4);
  room.setTestMode(true);

  Player player1(1, "Player1", 0xFF0000);
  room.addPlayer(player1);
  room.start();

  room.tick();

  EXPECT_FALSE(room.isFinished());
}

TEST(GameRoomTest, VictoryConditionOnePlayerWins) {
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

TEST(GameRoomTest, VictoryConditionNoPlayers) {
  GameRoom room(1, 4);
  room.setTestMode(true);
  room.start();

  room.tick();

  EXPECT_TRUE(room.isFinished());
  EXPECT_FALSE(room.isRunning());
}

TEST(GameRoomTest, StateCallback) {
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

TEST(GameRoomTest, GetState) {
  GameRoom room(1, 4);
  const GameState& state = room.getState();
  
  EXPECT_EQ(state.getTick(), 0);
}

TEST(GameRoomTest, GetStateMutable) {
  GameRoom room(1, 4);
  GameState& state = room.getState();
  state.setTick(5);
  
  EXPECT_EQ(state.getTick(), 5);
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
