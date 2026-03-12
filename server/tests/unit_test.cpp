#include <gtest/gtest.h>
#include "strategium/world/unit.h"
#include "strategium/world/building.h"

using namespace strategium;

TEST(WorkerTest, ConstructionAndProperties) {
  Worker worker;

  EXPECT_EQ(worker.getUnitType(), UnitType::Worker);
  EXPECT_EQ(worker.getHealth(), 50);
  EXPECT_EQ(worker.getMaxHealth(), 50);
  EXPECT_EQ(worker.getSpeed(), 1.0f);
  EXPECT_EQ(worker.getCarriedFood(), 0);
  EXPECT_EQ(worker.getCarriedStone(), 0);

  worker.setPosition(10, 20);
  worker.setOwnerId(1);
  EXPECT_EQ(worker.getX(), 10);
  EXPECT_EQ(worker.getY(), 20);
  EXPECT_EQ(worker.getOwnerId(), 1);

  worker.setCarriedFood(5);
  worker.setCarriedStone(3);
  EXPECT_EQ(worker.getCarriedFood(), 5);
  EXPECT_EQ(worker.getCarriedStone(), 3);

  worker.setSpeed(2.0f);
  EXPECT_EQ(worker.getSpeed(), 2.0f);

  worker.setCurrentCommandId(42);
  EXPECT_EQ(worker.getCurrentCommandId(), 42);
}

TEST(WorkerTest, DamageAndHealth) {
  Worker worker;
  worker.setHealth(30);
  EXPECT_EQ(worker.getHealth(), 30);
  EXPECT_LT(worker.getHealth(), worker.getMaxHealth());
}

TEST(WorkerTest, Update) {
  Worker worker;
  worker.update(1);
  EXPECT_EQ(worker.getHealth(), 50);
}

TEST(WarriorTest, ConstructionAndProperties) {
  Warrior warrior;

  EXPECT_EQ(warrior.getUnitType(), UnitType::Warrior);
  EXPECT_EQ(warrior.getHealth(), 100);
  EXPECT_EQ(warrior.getMaxHealth(), 100);
  EXPECT_EQ(warrior.getSpeed(), 1.5f);
  EXPECT_EQ(warrior.getDamage(), 10);
  EXPECT_EQ(warrior.getAttackRange(), 1);

  warrior.setPosition(15, 25);
  EXPECT_EQ(warrior.getX(), 15);
  EXPECT_EQ(warrior.getY(), 25);

  warrior.setDamage(20);
  warrior.setAttackRange(3);
  EXPECT_EQ(warrior.getDamage(), 20);
  EXPECT_EQ(warrior.getAttackRange(), 3);
}

TEST(WarriorTest, Update) {
  Warrior warrior;
  warrior.update(1);
  EXPECT_EQ(warrior.getHealth(), 100);
}

TEST(MainHallTest, ConstructionAndProduction) {
  MainHall hall;

  EXPECT_EQ(hall.getBuildingType(), BuildingType::MainHall);
  EXPECT_EQ(hall.getHealth(), 500);
  EXPECT_EQ(hall.getMaxHealth(), 500);
  EXPECT_EQ(hall.getBuildWidth(), 3);
  EXPECT_EQ(hall.getBuildHeight(), 3);
  EXPECT_EQ(hall.getProductionCooldown(), 10);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
  EXPECT_FALSE(hall.canProduce());

  hall.update(1);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 1);

  hall.update(2);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 2);

  for (int i = 0; i < 8; ++i) {
    hall.update(i);
  }
  EXPECT_TRUE(hall.canProduce());

  hall.resetProductionTimer();
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
  EXPECT_FALSE(hall.canProduce());

  hall.setProductionCooldown(20);
  EXPECT_EQ(hall.getProductionCooldown(), 20);
}

TEST(MainHallTest, DamageAndDestroyed) {
  MainHall hall;
  hall.setHealth(300);
  EXPECT_EQ(hall.getHealth(), 300);
  EXPECT_LT(hall.getHealth(), hall.getMaxHealth());

  hall.setHealth(0);
  EXPECT_EQ(hall.getHealth(), 0);
}

TEST(WallTest, ConstructionAndProperties) {
  Wall wall;

  EXPECT_EQ(wall.getBuildingType(), BuildingType::Wall);
  EXPECT_EQ(wall.getHealth(), 200);
  EXPECT_EQ(wall.getMaxHealth(), 200);
  EXPECT_EQ(wall.getBuildWidth(), 1);
  EXPECT_EQ(wall.getBuildHeight(), 1);

  wall.setComplete(false);
  EXPECT_FALSE(wall.isComplete());
  wall.setComplete(true);
  EXPECT_TRUE(wall.isComplete());

  wall.setDimensions(3, 2);
  EXPECT_EQ(wall.getBuildWidth(), 3);
  EXPECT_EQ(wall.getBuildHeight(), 2);

  wall.setBuildingType(BuildingType::Storage);
  EXPECT_EQ(wall.getBuildingType(), BuildingType::Storage);

  wall.update(1);
  EXPECT_EQ(wall.getHealth(), 200);
}

TEST(StorageTest, ConstructionAndProperties) {
  Storage storage;

  EXPECT_EQ(storage.getBuildingType(), BuildingType::Storage);
  EXPECT_EQ(storage.getHealth(), 300);
  EXPECT_EQ(storage.getMaxHealth(), 300);
  EXPECT_EQ(storage.getBuildWidth(), 2);
  EXPECT_EQ(storage.getBuildHeight(), 2);
  EXPECT_EQ(storage.getResourceBonus(), 50);

  storage.update(1);
  EXPECT_EQ(storage.getHealth(), 300);
}

TEST(BarracksTest, ConstructionAndProduction) {
  Barracks barracks;

  EXPECT_EQ(barracks.getBuildingType(), BuildingType::Barracks);
  EXPECT_EQ(barracks.getHealth(), 400);
  EXPECT_EQ(barracks.getMaxHealth(), 400);
  EXPECT_EQ(barracks.getBuildWidth(), 2);
  EXPECT_EQ(barracks.getBuildHeight(), 2);
  EXPECT_EQ(barracks.getProductionCooldown(), 15);
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 0);
  EXPECT_FALSE(barracks.canProduce());

  barracks.update(1);
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 1);

  barracks.update(2);
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 2);

  for (int i = 0; i < 13; ++i) {
    barracks.update(i);
  }
  EXPECT_TRUE(barracks.canProduce());

  barracks.resetProductionTimer();
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 0);
}
