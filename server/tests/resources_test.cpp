#include <gtest/gtest.h>
#include "strategium/core/player.h"

using namespace strategium;

TEST(ResourcesTest, DefaultConstructor) {
  Resources res;
  EXPECT_EQ(res.food, 0);
  EXPECT_EQ(res.stone, 0);
}

TEST(ResourcesTest, CanAffordExact) {
  Resources res;
  res.food = 100;
  res.stone = 50;
  
  EXPECT_TRUE(res.canAfford(100, 50));
}

TEST(ResourcesTest, CanAffordMore) {
  Resources res;
  res.food = 100;
  res.stone = 50;
  
  EXPECT_TRUE(res.canAfford(50, 25));
}

TEST(ResourcesTest, CanAffordNotEnough) {
  Resources res;
  res.food = 50;
  res.stone = 25;
  
  EXPECT_FALSE(res.canAfford(100, 50));
  EXPECT_FALSE(res.canAfford(60, 25));
  EXPECT_FALSE(res.canAfford(50, 30));
}

TEST(ResourcesTest, CanAffordZero) {
  Resources res;
  res.food = 0;
  res.stone = 0;
  
  EXPECT_TRUE(res.canAfford(0, 0));
  EXPECT_FALSE(res.canAfford(1, 0));
  EXPECT_FALSE(res.canAfford(0, 1));
}

TEST(ResourcesTest, SpendExact) {
  Resources res;
  res.food = 100;
  res.stone = 50;
  
  res.spend(100, 50);
  
  EXPECT_EQ(res.food, 0);
  EXPECT_EQ(res.stone, 0);
}

TEST(ResourcesTest, SpendPartial) {
  Resources res;
  res.food = 100;
  res.stone = 50;
  
  res.spend(30, 20);
  
  EXPECT_EQ(res.food, 70);
  EXPECT_EQ(res.stone, 30);
}

TEST(ResourcesTest, SpendToNegative) {
  Resources res;
  res.food = 50;
  res.stone = 25;
  
  res.spend(100, 50);
  
  EXPECT_EQ(res.food, -50);
  EXPECT_EQ(res.stone, -25);
}

TEST(ResourcesTest, Add) {
  Resources res;
  res.food = 50;
  res.stone = 25;
  
  res.add(30, 15);
  
  EXPECT_EQ(res.food, 80);
  EXPECT_EQ(res.stone, 40);
}

TEST(ResourcesTest, AddZero) {
  Resources res;
  res.food = 50;
  res.stone = 25;
  
  res.add(0, 0);
  
  EXPECT_EQ(res.food, 50);
  EXPECT_EQ(res.stone, 25);
}

TEST(ResourcesTest, AddNegative) {
  Resources res;
  res.food = 50;
  res.stone = 25;
  
  res.add(-10, -5);
  
  EXPECT_EQ(res.food, 40);
  EXPECT_EQ(res.stone, 20);
}

TEST(ResourcesTest, ChainOperations) {
  Resources res;
  res.food = 100;
  res.stone = 50;
  
  res.spend(30, 20);
  res.add(10, 5);
  res.spend(5, 5);
  
  EXPECT_EQ(res.food, 75);
  EXPECT_EQ(res.stone, 30);
}

TEST(PlayerTest, Constructor) {
  Player player(1, "TestPlayer", 0xFF0000);
  
  EXPECT_EQ(player.getId(), 1);
  EXPECT_EQ(player.getName(), "TestPlayer");
  EXPECT_EQ(player.getColor(), 0xFF0000);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Active);
}

TEST(PlayerTest, DefaultConstructor) {
  Player player;
  
  EXPECT_EQ(player.getId(), -1);
  EXPECT_EQ(player.getName(), "");
  EXPECT_EQ(player.getColor(), 0);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Active);
}

TEST(PlayerTest, SetStatus) {
  Player player(1, "Test", 0);
  
  player.setStatus(PlayerStatus::Defeated);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Defeated);
  EXPECT_FALSE(player.isAlive());
  
  player.setStatus(PlayerStatus::Disconnected);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Disconnected);
  EXPECT_FALSE(player.isAlive());
}

TEST(PlayerTest, IsAlive) {
  Player player(1, "Test", 0);
  EXPECT_TRUE(player.isAlive());
  
  player.setStatus(PlayerStatus::Defeated);
  EXPECT_FALSE(player.isAlive());
}

TEST(PlayerTest, SetResources) {
  Player player(1, "Test", 0);
  Resources res;
  res.food = 200;
  res.stone = 100;
  
  player.setResources(res);
  
  EXPECT_EQ(player.getResources().food, 200);
  EXPECT_EQ(player.getResources().stone, 100);
}

TEST(PlayerTest, AddEntityId) {
  Player player(1, "Test", 0);
  
  player.addEntityId(1);
  player.addEntityId(2);
  player.addEntityId(3);
  
  const auto& ids = player.getEntityIds();
  EXPECT_EQ(ids.size(), 3);
  EXPECT_EQ(ids[0], 1);
  EXPECT_EQ(ids[1], 2);
  EXPECT_EQ(ids[2], 3);
}

TEST(PlayerTest, RemoveEntityId) {
  Player player(1, "Test", 0);
  
  player.addEntityId(1);
  player.addEntityId(2);
  player.addEntityId(3);
  
  player.removeEntityId(2);
  
  const auto& ids = player.getEntityIds();
  EXPECT_EQ(ids.size(), 2);
  EXPECT_EQ(ids[0], 1);
  EXPECT_EQ(ids[1], 3);
}

TEST(PlayerTest, RemoveNonExistentEntityId) {
  Player player(1, "Test", 0);
  
  player.addEntityId(1);
  player.addEntityId(3);
  
  player.removeEntityId(2);
  
  const auto& ids = player.getEntityIds();
  EXPECT_EQ(ids.size(), 2);
  EXPECT_EQ(ids[0], 1);
  EXPECT_EQ(ids[1], 3);
}

TEST(PlayerTest, RemoveAllEntityIds) {
  Player player(1, "Test", 0);
  
  player.addEntityId(1);
  player.addEntityId(2);
  player.addEntityId(3);
  
  player.removeEntityId(1);
  player.removeEntityId(2);
  player.removeEntityId(3);
  
  EXPECT_EQ(player.getEntityIds().size(), 0);
}

TEST(PlayerTest, EmptyName) {
  Player player(1, "", 0);
  EXPECT_EQ(player.getName(), "");
}

TEST(PlayerTest, LongName) {
  std::string long_name(1000, 'A');
  Player player(1, long_name, 0);
  EXPECT_EQ(player.getName(), long_name);
}

TEST(PlayerTest, SpecialCharactersInName) {
  Player player(1, "Player@#$%^&*()", 0);
  EXPECT_EQ(player.getName(), "Player@#$%^&*()");
}

TEST(PlayerTest, UnicodeName) {
  Player player(1, "Игрок", 0);
  EXPECT_EQ(player.getName(), "Игрок");
}

TEST(PlayerTest, MultiplePlayers) {
  Player player1(1, "Player1", 0xFF0000);
  Player player2(2, "Player2", 0x00FF00);
  Player player3(3, "Player3", 0x0000FF);
  
  EXPECT_EQ(player1.getId(), 1);
  EXPECT_EQ(player2.getId(), 2);
  EXPECT_EQ(player3.getId(), 3);
  
  EXPECT_NE(player1.getColor(), player2.getColor());
  EXPECT_NE(player2.getColor(), player3.getColor());
  EXPECT_NE(player1.getColor(), player3.getColor());
}
