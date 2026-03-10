#include <gtest/gtest.h>
#include "strategium/world/unit.h"
#include "strategium/world/building.h"

using namespace strategium;

TEST(WorkerTest, Constructor) {
  Worker worker;
  
  EXPECT_EQ(worker.getUnitType(), UnitType::Worker);
  EXPECT_EQ(worker.getHealth(), 50);
  EXPECT_EQ(worker.getMaxHealth(), 50);
  EXPECT_EQ(worker.getSpeed(), 1.0f);
  EXPECT_EQ(worker.getCarriedFood(), 0);
  EXPECT_EQ(worker.getCarriedStone(), 0);
}

TEST(WorkerTest, SetCarriedResources) {
  Worker worker;
  worker.setCarriedFood(5);
  worker.setCarriedStone(3);
  
  EXPECT_EQ(worker.getCarriedFood(), 5);
  EXPECT_EQ(worker.getCarriedStone(), 3);
}

TEST(WorkerTest, Update) {
  Worker worker;
  worker.update(1);
  
  EXPECT_EQ(worker.getHealth(), 50);
}

TEST(WorkerTest, SetPosition) {
  Worker worker;
  worker.setPosition(10, 20);
  
  EXPECT_EQ(worker.getX(), 10);
  EXPECT_EQ(worker.getY(), 20);
}

TEST(WorkerTest, SetOwnerId) {
  Worker worker;
  worker.setOwnerId(1);
  
  EXPECT_EQ(worker.getOwnerId(), 1);
}

TEST(WorkerTest, SetHealth) {
  Worker worker;
  worker.setHealth(30);
  
  EXPECT_EQ(worker.getHealth(), 30);
}

TEST(WorkerTest, Damage) {
  Worker worker;
  worker.setHealth(30);
  
  EXPECT_LT(worker.getHealth(), worker.getMaxHealth());
}

TEST(WarriorTest, Constructor) {
  Warrior warrior;
  
  EXPECT_EQ(warrior.getUnitType(), UnitType::Warrior);
  EXPECT_EQ(warrior.getHealth(), 100);
  EXPECT_EQ(warrior.getMaxHealth(), 100);
  EXPECT_EQ(warrior.getSpeed(), 1.5f);
  EXPECT_EQ(warrior.getDamage(), 10);
  EXPECT_EQ(warrior.getAttackRange(), 1);
}

TEST(WarriorTest, SetDamage) {
  Warrior warrior;
  warrior.setDamage(20);
  
  EXPECT_EQ(warrior.getDamage(), 20);
}

TEST(WarriorTest, SetAttackRange) {
  Warrior warrior;
  warrior.setAttackRange(3);
  
  EXPECT_EQ(warrior.getAttackRange(), 3);
}

TEST(WarriorTest, Update) {
  Warrior warrior;
  warrior.update(1);
  
  EXPECT_EQ(warrior.getHealth(), 100);
}

TEST(WarriorTest, SetPosition) {
  Warrior warrior;
  warrior.setPosition(15, 25);
  
  EXPECT_EQ(warrior.getX(), 15);
  EXPECT_EQ(warrior.getY(), 25);
}

TEST(UnitTest, SetCurrentCommandId) {
  Worker worker;
  worker.setCurrentCommandId(42);
  
  EXPECT_EQ(worker.getCurrentCommandId(), 42);
}

TEST(UnitTest, SetSpeed) {
  Worker worker;
  worker.setSpeed(2.0f);
  
  EXPECT_EQ(worker.getSpeed(), 2.0f);
}

TEST(MainHallTest, Constructor) {
  MainHall hall;
  
  EXPECT_EQ(hall.getBuildingType(), BuildingType::MainHall);
  EXPECT_EQ(hall.getHealth(), 500);
  EXPECT_EQ(hall.getMaxHealth(), 500);
  EXPECT_EQ(hall.getBuildWidth(), 3);
  EXPECT_EQ(hall.getBuildHeight(), 3);
  EXPECT_EQ(hall.getProductionCooldown(), 10);
}

TEST(MainHallTest, CanProduce) {
  MainHall hall;
  
  EXPECT_FALSE(hall.canProduce());
  
  for (int i = 0; i < 10; ++i) {
    hall.update(i);
  }
  
  EXPECT_TRUE(hall.canProduce());
}

TEST(MainHallTest, UpdateIncrementsTimer) {
  MainHall hall;
  
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
  
  hall.update(1);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 1);
  
  hall.update(2);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 2);
}

TEST(MainHallTest, ResetProductionTimer) {
  MainHall hall;
  
  for (int i = 0; i < 15; ++i) {
    hall.update(i);
  }
  
  hall.resetProductionTimer();
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
}

TEST(MainHallTest, SetProductionCooldown) {
  MainHall hall;
  hall.setProductionCooldown(20);
  
  EXPECT_EQ(hall.getProductionCooldown(), 20);
}

TEST(WallTest, Constructor) {
  Wall wall;
  
  EXPECT_EQ(wall.getBuildingType(), BuildingType::Wall);
  EXPECT_EQ(wall.getHealth(), 200);
  EXPECT_EQ(wall.getMaxHealth(), 200);
  EXPECT_EQ(wall.getBuildWidth(), 1);
  EXPECT_EQ(wall.getBuildHeight(), 1);
}

TEST(WallTest, Update) {
  Wall wall;
  wall.update(1);
  
  EXPECT_EQ(wall.getHealth(), 200);
}

TEST(StorageTest, Constructor) {
  Storage storage;
  
  EXPECT_EQ(storage.getBuildingType(), BuildingType::Storage);
  EXPECT_EQ(storage.getHealth(), 300);
  EXPECT_EQ(storage.getMaxHealth(), 300);
  EXPECT_EQ(storage.getBuildWidth(), 2);
  EXPECT_EQ(storage.getBuildHeight(), 2);
  EXPECT_EQ(storage.getResourceBonus(), 50);
}

TEST(StorageTest, Update) {
  Storage storage;
  storage.update(1);
  
  EXPECT_EQ(storage.getHealth(), 300);
}

TEST(BarracksTest, Constructor) {
  Barracks barracks;
  
  EXPECT_EQ(barracks.getBuildingType(), BuildingType::Barracks);
  EXPECT_EQ(barracks.getHealth(), 400);
  EXPECT_EQ(barracks.getMaxHealth(), 400);
  EXPECT_EQ(barracks.getBuildWidth(), 2);
  EXPECT_EQ(barracks.getBuildHeight(), 2);
  EXPECT_EQ(barracks.getProductionCooldown(), 15);
}

TEST(BarracksTest, CanProduce) {
  Barracks barracks;
  
  EXPECT_FALSE(barracks.canProduce());
  
  for (int i = 0; i < 15; ++i) {
    barracks.update(i);
  }
  
  EXPECT_TRUE(barracks.canProduce());
}

TEST(BarracksTest, UpdateIncrementsTimer) {
  Barracks barracks;
  
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 0);
  
  barracks.update(1);
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 1);
  
  barracks.update(2);
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 2);
}

TEST(BarracksTest, ResetProductionTimer) {
  Barracks barracks;
  
  for (int i = 0; i < 20; ++i) {
    barracks.update(i);
  }
  
  barracks.resetProductionTimer();
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 0);
}

TEST(BuildingTest, SetComplete) {
  Wall wall;
  wall.setComplete(false);
  EXPECT_FALSE(wall.isComplete());
  
  wall.setComplete(true);
  EXPECT_TRUE(wall.isComplete());
}

TEST(BuildingTest, SetDimensions) {
  Wall wall;
  wall.setDimensions(3, 2);
  
  EXPECT_EQ(wall.getBuildWidth(), 3);
  EXPECT_EQ(wall.getBuildHeight(), 2);
}

TEST(BuildingTest, SetBuildingType) {
  Wall wall;
  wall.setBuildingType(BuildingType::Storage);
  
  EXPECT_EQ(wall.getBuildingType(), BuildingType::Storage);
}

TEST(MainHallTest, Damage) {
  MainHall hall;
  hall.setHealth(300);
  
  EXPECT_EQ(hall.getHealth(), 300);
  EXPECT_LT(hall.getHealth(), hall.getMaxHealth());
}

TEST(MainHallTest, Destroyed) {
  MainHall hall;
  hall.setHealth(0);
  
  EXPECT_EQ(hall.getHealth(), 0);
}
