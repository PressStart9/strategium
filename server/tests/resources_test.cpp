#include <gtest/gtest.h>
#include "strategium/core/player.h"

using namespace strategium;

TEST(ResourcesTest, DefaultAndBasicOperations) {
  Resources res;
  EXPECT_EQ(res.food, 0);
  EXPECT_EQ(res.stone, 0);

  res.food = 100;
  res.stone = 50;
  EXPECT_TRUE(res.canAfford(100, 50));
  EXPECT_TRUE(res.canAfford(50, 25));
  EXPECT_FALSE(res.canAfford(101, 50));
  EXPECT_FALSE(res.canAfford(100, 51));

  res.food = 0;
  res.stone = 0;
  EXPECT_TRUE(res.canAfford(0, 0));
  EXPECT_FALSE(res.canAfford(1, 0));
  EXPECT_FALSE(res.canAfford(0, 1));
}

TEST(ResourcesTest, SpendAndAdd) {
  Resources res;
  res.food = 100;
  res.stone = 50;

  res.spend(100, 50);
  EXPECT_EQ(res.food, 0);
  EXPECT_EQ(res.stone, 0);

  res.food = 100;
  res.stone = 50;
  res.spend(30, 20);
  EXPECT_EQ(res.food, 70);
  EXPECT_EQ(res.stone, 30);

  res.add(30, 15);
  EXPECT_EQ(res.food, 100);
  EXPECT_EQ(res.stone, 45);

  res.add(-10, -5);
  EXPECT_EQ(res.food, 90);
  EXPECT_EQ(res.stone, 40);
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

TEST(PlayerTest, ConstructionAndBasicProperties) {
  Player player(1, "TestPlayer", 0xFF0000);
  EXPECT_EQ(player.getId(), 1);
  EXPECT_EQ(player.getName(), "TestPlayer");
  EXPECT_EQ(player.getColor(), 0xFF0000);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Active);
  EXPECT_TRUE(player.isAlive());

  Player default_player;
  EXPECT_EQ(default_player.getId(), -1);
  EXPECT_EQ(default_player.getName(), "");
  EXPECT_EQ(default_player.getColor(), 0);
  EXPECT_EQ(default_player.getStatus(), PlayerStatus::Active);
}

TEST(PlayerTest, StatusManagement) {
  Player player(1, "Test", 0);

  player.setStatus(PlayerStatus::Defeated);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Defeated);
  EXPECT_FALSE(player.isAlive());

  player.setStatus(PlayerStatus::Disconnected);
  EXPECT_EQ(player.getStatus(), PlayerStatus::Disconnected);
  EXPECT_FALSE(player.isAlive());

  player.setStatus(PlayerStatus::Active);
  EXPECT_TRUE(player.isAlive());
}

TEST(PlayerTest, ResourcesManagement) {
  Player player(1, "Test", 0);
  Resources res;
  res.food = 200;
  res.stone = 100;

  player.setResources(res);
  EXPECT_EQ(player.getResources().food, 200);
  EXPECT_EQ(player.getResources().stone, 100);
}

TEST(PlayerTest, EntityIdManagement) {
  Player player(1, "Test", 0);

  player.addEntityId(1);
  player.addEntityId(2);
  player.addEntityId(3);

  const auto& ids = player.getEntityIds();
  EXPECT_EQ(ids.size(), 3);
  EXPECT_EQ(ids[0], 1);
  EXPECT_EQ(ids[1], 2);
  EXPECT_EQ(ids[2], 3);

  player.removeEntityId(2);
  const auto& ids_after = player.getEntityIds();
  EXPECT_EQ(ids_after.size(), 2);
  EXPECT_EQ(ids_after[0], 1);
  EXPECT_EQ(ids_after[1], 3);

  player.removeEntityId(999);

  player.removeEntityId(1);
  player.removeEntityId(3);
  EXPECT_EQ(player.getEntityIds().size(), 0);
}

TEST(PlayerTest, NameEdgeCases) {
  Player empty_name(1, "", 0);
  EXPECT_EQ(empty_name.getName(), "");

  std::string long_name(1000, 'A');
  Player long_name_player(1, long_name, 0);
  EXPECT_EQ(long_name_player.getName(), long_name);

  Player special_chars(1, "Player@#$%^&*()", 0);
  EXPECT_EQ(special_chars.getName(), "Player@#$%^&*()");

  Player unicode(1, "Игрок", 0);
  EXPECT_EQ(unicode.getName(), "Игрок");
}

TEST(PlayerTest, MultiplePlayersUniqueIds) {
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
