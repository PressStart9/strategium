#include <gtest/gtest.h>
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/world/pathfinding.h"

using namespace strategium;

TEST(WorkerTest, DefaultProperties) {
  Worker worker;

  EXPECT_EQ(worker.getUnitType(), UnitType::Worker);
  EXPECT_EQ(worker.getType(), EntityType::Unit);
  EXPECT_EQ(worker.getHealth(), 50);
  EXPECT_EQ(worker.getMaxHealth(), 50);
  EXPECT_EQ(worker.getSpeed(), 1.0f);
  EXPECT_EQ(worker.getCarriedFood(), 0);
  EXPECT_EQ(worker.getCarriedStone(), 0);
  EXPECT_EQ(worker.getCarryCapacity(), 10);
  EXPECT_TRUE(worker.canCarryMore());
}

TEST(WorkerTest, CarryCapacity) {
  Worker worker;
  
  worker.addCarriedStone(5);
  EXPECT_EQ(worker.getCarriedStone(), 5);
  EXPECT_TRUE(worker.canCarryMore());
  
  worker.addCarriedStone(5);
  EXPECT_EQ(worker.getCarriedStone(), 10);
  EXPECT_FALSE(worker.canCarryMore());
  
  worker.addCarriedStone(5);
  EXPECT_EQ(worker.getCarriedStone(), 10);
}

TEST(WorkerTest, CarryFoodAndStone) {
  Worker worker;
  
  worker.addCarriedFood(3);
  worker.addCarriedStone(4);
  
  EXPECT_EQ(worker.getCarriedFood(), 3);
  EXPECT_EQ(worker.getCarriedStone(), 4);
  EXPECT_EQ(worker.getCarriedFood() + worker.getCarriedStone(), 7);
  EXPECT_TRUE(worker.canCarryMore());
  
  worker.addCarriedStone(3);
  EXPECT_EQ(worker.getCarriedStone(), 7);
  EXPECT_FALSE(worker.canCarryMore());
}

TEST(WorkerTest, ClearCarried) {
  Worker worker;
  
  worker.addCarriedFood(5);
  worker.addCarriedStone(5);
  
  EXPECT_EQ(worker.getCarriedFood(), 5);
  EXPECT_EQ(worker.getCarriedStone(), 5);
  
  worker.clearCarried();
  
  EXPECT_EQ(worker.getCarriedFood(), 0);
  EXPECT_EQ(worker.getCarriedStone(), 0);
  EXPECT_TRUE(worker.canCarryMore());
}

TEST(WorkerTest, UpdateResetsWorkingStateWhenReachedTarget) {
  Worker worker;
  worker.setState(UnitState::Working);
  worker.setTarget(10, 10);
  worker.setPosition(10, 10);
  
  worker.update(1);
  
  EXPECT_EQ(worker.getState(), UnitState::Idle);
  EXPECT_EQ(worker.getTargetX(), -1);
  EXPECT_EQ(worker.getTargetY(), -1);
}

TEST(WorkerTest, UpdateMovesAlongPath) {
  Worker worker;
  worker.setPosition(0, 0);
  worker.setState(UnitState::Moving);
  worker.setPath({{1, 0}, {2, 0}, {3, 0}});
  
  worker.update(1);
  
  EXPECT_EQ(worker.getX(), 1);
  EXPECT_EQ(worker.getY(), 0);
  EXPECT_EQ(worker.getPath().size(), 2);
}

TEST(WorkerTest, UpdateStopsWhenPathComplete) {
  Worker worker;
  worker.setPosition(0, 0);
  worker.setState(UnitState::Moving);
  worker.setTarget(1, 0);
  worker.setPath({{1, 0}});

  worker.update(1);

  EXPECT_EQ(worker.getX(), 1);
  EXPECT_EQ(worker.getY(), 0);
  EXPECT_EQ(worker.getPath().size(), 0);
  EXPECT_EQ(worker.getState(), UnitState::Idle);
}

TEST(WarriorTest, DefaultProperties) {
  Warrior warrior;

  EXPECT_EQ(warrior.getUnitType(), UnitType::Warrior);
  EXPECT_EQ(warrior.getType(), EntityType::Unit);
  EXPECT_EQ(warrior.getHealth(), 100);
  EXPECT_EQ(warrior.getMaxHealth(), 100);
  EXPECT_EQ(warrior.getSpeed(), 1.5f);
  EXPECT_EQ(warrior.getDamage(), 10);
  EXPECT_EQ(warrior.getAttackRange(), 1);
  EXPECT_EQ(warrior.getAttackCooldown(), 5);
}

TEST(WarriorTest, CanAttackBasedOnCooldown) {
  Warrior warrior;
  
  EXPECT_FALSE(warrior.canAttack());
  
  warrior.incrementAttackTimer();
  EXPECT_FALSE(warrior.canAttack());
  
  warrior.incrementAttackTimer();
  EXPECT_FALSE(warrior.canAttack());
  
  warrior.incrementAttackTimer();
  EXPECT_FALSE(warrior.canAttack());
  
  warrior.incrementAttackTimer();
  EXPECT_FALSE(warrior.canAttack());
  
  warrior.incrementAttackTimer();
  EXPECT_TRUE(warrior.canAttack());
}

TEST(WarriorTest, ResetAttackTimer) {
  Warrior warrior;
  
  for (int i = 0; i < 10; ++i) {
    warrior.incrementAttackTimer();
  }
  
  EXPECT_TRUE(warrior.canAttack());
  
  warrior.resetAttackTimer();
  
  EXPECT_FALSE(warrior.canAttack());
}

TEST(WarriorTest, UpdateIncrementsAttackTimer) {
  Warrior warrior;
  warrior.setState(UnitState::Fighting);
  warrior.setTargetEntityId(1);
  
  EXPECT_EQ(warrior.getTicksSinceLastAttack(), 0);
  
  warrior.update(1);
  
  EXPECT_EQ(warrior.getTicksSinceLastAttack(), 1);
}

TEST(WarriorTest, UpdateMovesAlongPath) {
  Warrior warrior;
  warrior.setPosition(0, 0);
  warrior.setState(UnitState::Moving);
  warrior.setPath({{1, 0}, {2, 0}});
  
  warrior.update(1);
  
  EXPECT_EQ(warrior.getX(), 1);
  EXPECT_EQ(warrior.getY(), 0);
  EXPECT_EQ(warrior.getPath().size(), 1);
}

TEST(MainHallTest, DefaultProperties) {
  MainHall hall;

  EXPECT_EQ(hall.getBuildingType(), BuildingType::MainHall);
  EXPECT_EQ(hall.getType(), EntityType::Building);
  EXPECT_EQ(hall.getHealth(), 500);
  EXPECT_EQ(hall.getMaxHealth(), 500);
  EXPECT_EQ(hall.getBuildWidth(), 3);
  EXPECT_EQ(hall.getBuildHeight(), 3);
  EXPECT_EQ(hall.getProductionCooldown(), 10);
}

TEST(MainHallTest, ProductionCooldown) {
  MainHall hall;
  
  EXPECT_FALSE(hall.canProduce());
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
  
  for (int i = 0; i < 9; ++i) {
    hall.update(i);
    EXPECT_FALSE(hall.canProduce());
  }
  
  hall.update(10);
  EXPECT_TRUE(hall.canProduce());
}

TEST(MainHallTest, ResetProductionTimer) {
  MainHall hall;
  
  for (int i = 0; i < 15; ++i) {
    hall.update(i);
  }
  
  EXPECT_TRUE(hall.canProduce());
  
  hall.resetProductionTimer();
  
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
  EXPECT_FALSE(hall.canProduce());
}

TEST(MainHallTest, UpdateIncrementsProductionTimer) {
  MainHall hall;
  
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 0);
  
  hall.update(1);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 1);
  
  hall.update(2);
  EXPECT_EQ(hall.getTicksSinceLastProduction(), 2);
}

TEST(MainHallTest, TakeDamage) {
  MainHall hall;
  
  EXPECT_EQ(hall.getHealth(), 500);
  
  hall.takeDamage(100);
  EXPECT_EQ(hall.getHealth(), 400);
  EXPECT_TRUE(hall.isAlive());
  
  hall.takeDamage(400);
  EXPECT_EQ(hall.getHealth(), 0);
  EXPECT_FALSE(hall.isAlive());
}

TEST(WallTest, DefaultProperties) {
  Wall wall;

  EXPECT_EQ(wall.getBuildingType(), BuildingType::Wall);
  EXPECT_EQ(wall.getType(), EntityType::Building);
  EXPECT_EQ(wall.getHealth(), 200);
  EXPECT_EQ(wall.getMaxHealth(), 200);
  EXPECT_EQ(wall.getBuildWidth(), 1);
  EXPECT_EQ(wall.getBuildHeight(), 1);
}

TEST(WallTest, SetDimensions) {
  Wall wall;
  
  wall.setDimensions(3, 2);
  EXPECT_EQ(wall.getBuildWidth(), 3);
  EXPECT_EQ(wall.getBuildHeight(), 2);
}

TEST(WallTest, SetComplete) {
  Wall wall;
  
  EXPECT_TRUE(wall.isComplete());
  
  wall.setComplete(false);
  EXPECT_FALSE(wall.isComplete());
  
  wall.setComplete(true);
  EXPECT_TRUE(wall.isComplete());
}

TEST(WallTest, TakeDamage) {
  Wall wall;
  
  wall.takeDamage(50);
  EXPECT_EQ(wall.getHealth(), 150);
  EXPECT_TRUE(wall.isAlive());
  
  wall.takeDamage(150);
  EXPECT_EQ(wall.getHealth(), 0);
  EXPECT_FALSE(wall.isAlive());
}

TEST(StorageTest, DefaultProperties) {
  Storage storage;

  EXPECT_EQ(storage.getBuildingType(), BuildingType::Storage);
  EXPECT_EQ(storage.getType(), EntityType::Building);
  EXPECT_EQ(storage.getHealth(), 300);
  EXPECT_EQ(storage.getMaxHealth(), 300);
  EXPECT_EQ(storage.getBuildWidth(), 2);
  EXPECT_EQ(storage.getBuildHeight(), 2);
  EXPECT_EQ(storage.getResourceBonus(), 50);
}

TEST(StorageTest, TakeDamage) {
  Storage storage;
  
  storage.takeDamage(100);
  EXPECT_EQ(storage.getHealth(), 200);
  EXPECT_TRUE(storage.isAlive());
  
  storage.takeDamage(200);
  EXPECT_EQ(storage.getHealth(), 0);
  EXPECT_FALSE(storage.isAlive());
}

TEST(BarracksTest, DefaultProperties) {
  Barracks barracks;

  EXPECT_EQ(barracks.getBuildingType(), BuildingType::Barracks);
  EXPECT_EQ(barracks.getType(), EntityType::Building);
  EXPECT_EQ(barracks.getHealth(), 400);
  EXPECT_EQ(barracks.getMaxHealth(), 400);
  EXPECT_EQ(barracks.getBuildWidth(), 2);
  EXPECT_EQ(barracks.getBuildHeight(), 2);
  EXPECT_EQ(barracks.getProductionCooldown(), 15);
}

TEST(BarracksTest, ProductionCooldown) {
  Barracks barracks;
  
  EXPECT_FALSE(barracks.canProduce());
  
  for (int i = 0; i < 14; ++i) {
    barracks.update(i);
    EXPECT_FALSE(barracks.canProduce());
  }
  
  barracks.update(15);
  EXPECT_TRUE(barracks.canProduce());
}

TEST(BarracksTest, ResetProductionTimer) {
  Barracks barracks;
  
  for (int i = 0; i < 20; ++i) {
    barracks.update(i);
  }
  
  EXPECT_TRUE(barracks.canProduce());
  
  barracks.resetProductionTimer();
  
  EXPECT_EQ(barracks.getTicksSinceLastProduction(), 0);
  EXPECT_FALSE(barracks.canProduce());
}

TEST(BarracksTest, TakeDamage) {
  Barracks barracks;
  
  barracks.takeDamage(200);
  EXPECT_EQ(barracks.getHealth(), 200);
  EXPECT_TRUE(barracks.isAlive());
  
  barracks.takeDamage(200);
  EXPECT_EQ(barracks.getHealth(), 0);
  EXPECT_FALSE(barracks.isAlive());
}

TEST(UnitPathfindingTest, WorkerFindsPath) {
  Worker worker;
  worker.setPosition(0, 0);
  
  Map map(10, 10);
  
  Pathfinding pathfinding;
  auto path = pathfinding.findPath(map, 0, 0, 5, 5, false);
  
  EXPECT_GT(path.size(), 0);
  EXPECT_EQ(path.back().first, 5);
  EXPECT_EQ(path.back().second, 5);
}

TEST(UnitPathfindingTest, WarriorFindsPath) {
  Warrior warrior;
  warrior.setPosition(0, 0);
  
  Map map(10, 10);
  
  Pathfinding pathfinding;
  auto path = pathfinding.findPath(map, 0, 0, 9, 9, false);
  
  EXPECT_GT(path.size(), 0);
  EXPECT_EQ(path.back().first, 9);
  EXPECT_EQ(path.back().second, 9);
}

TEST(UnitPathfindingTest, PathBlockedByWall) {
  Map map(10, 10);
  
  Cell wall;
  wall.setType(CellType::Wall);
  wall.setPassable(false);
  
  for (int x = 0; x < 10; ++x) {
    map.setCell(x, 5, wall);
  }
  
  Pathfinding pathfinding;
  auto path = pathfinding.findPath(map, 0, 0, 9, 9, false);
  
  EXPECT_EQ(path.size(), 0);
}

TEST(EntityInheritanceTest, UnitIsEntity) {
  Worker worker;
  
  worker.setId(42);
  worker.setOwnerId(1);
  worker.setPosition(10, 20);
  worker.setHealth(30);
  
  EXPECT_EQ(worker.getId(), 42);
  EXPECT_EQ(worker.getOwnerId(), 1);
  EXPECT_EQ(worker.getX(), 10);
  EXPECT_EQ(worker.getY(), 20);
  EXPECT_EQ(worker.getHealth(), 30);
}

TEST(EntityInheritanceTest, BuildingIsEntity) {
  MainHall hall;
  
  hall.setId(100);
  hall.setOwnerId(2);
  hall.setPosition(5, 5);
  hall.setHealth(250);
  
  EXPECT_EQ(hall.getId(), 100);
  EXPECT_EQ(hall.getOwnerId(), 2);
  EXPECT_EQ(hall.getX(), 5);
  EXPECT_EQ(hall.getY(), 5);
  EXPECT_EQ(hall.getHealth(), 250);
}

TEST(EntityInheritanceTest, PolymorphicUpdate) {
  Worker worker;
  Warrior warrior;
  MainHall hall;
  
  EXPECT_NO_THROW(worker.update(1));
  EXPECT_NO_THROW(warrior.update(1));
  EXPECT_NO_THROW(hall.update(1));
}
