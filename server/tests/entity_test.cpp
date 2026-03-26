#include <gtest/gtest.h>
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/world/pathfinding.h"
#include "strategium/game/game_state.h"
#include "strategium/core/player.h"
#include <fstream>
#include <algorithm>
#include <vector>

using namespace strategium;

class TestEntity : public Entity {
public:
  void update(int tick) override { (void)tick; }
};

TEST(EntityTest, DefaultState) {
  TestEntity entity;
  EXPECT_EQ(entity.getId(), 0);
  EXPECT_EQ(entity.getType(), EntityType::None);
  EXPECT_EQ(entity.getOwnerId(), -1);
  EXPECT_EQ(entity.getX(), 0);
  EXPECT_EQ(entity.getY(), 0);
  EXPECT_EQ(entity.getHealth(), 100);
  EXPECT_EQ(entity.getMaxHealth(), 100);
  EXPECT_TRUE(entity.isAlive());
}

TEST(EntityTest, StateModification) {
  TestEntity entity;
  
  entity.setId(42);
  entity.setOwnerId(5);
  entity.setPosition(10, 20);
  entity.setHealth(50);
  
  EXPECT_EQ(entity.getId(), 42);
  EXPECT_EQ(entity.getOwnerId(), 5);
  EXPECT_EQ(entity.getX(), 10);
  EXPECT_EQ(entity.getY(), 20);
  EXPECT_EQ(entity.getHealth(), 50);
  EXPECT_TRUE(entity.isAlive());
}

TEST(EntityTest, TakeDamage) {
  TestEntity entity;
  entity.setHealth(100);
  
  entity.takeDamage(30);
  EXPECT_EQ(entity.getHealth(), 70);
  EXPECT_TRUE(entity.isAlive());
  
  entity.takeDamage(70);
  EXPECT_EQ(entity.getHealth(), 0);
  EXPECT_FALSE(entity.isAlive());
}

TEST(EntityTest, TakeDamageClamped) {
  TestEntity entity;
  entity.setHealth(50);
  
  entity.takeDamage(100);
  EXPECT_EQ(entity.getHealth(), 0);
  EXPECT_FALSE(entity.isAlive());
}

TEST(WorldTest, InitializeCreatesMap) {
  World world;
  
  EXPECT_EQ(world.getMap().getWidth(), 0);
  EXPECT_EQ(world.getMap().getHeight(), 0);
  
  world.initialize(30, 20);
  
  EXPECT_EQ(world.getMap().getWidth(), 30);
  EXPECT_EQ(world.getMap().getHeight(), 20);
  EXPECT_EQ(world.getMap().getCell(0, 0).getType(), CellType::Surface);
}

TEST(WorldTest, LoadMapFromFile) {
  std::ofstream file("test_world_map.txt");
  file << "5 5\n";
  file << ".....\n";
  file << "..S..\n";
  file << ".....\n";
  file << ".....\n";
  file << ".....\n";
  file.close();
  
  World world;
  world.loadMap("test_world_map.txt");
  
  EXPECT_EQ(world.getMap().getWidth(), 5);
  EXPECT_EQ(world.getMap().getHeight(), 5);
  
  std::remove("test_world_map.txt");
}

TEST(WorldTest, AddEntityAssignsUniqueId) {
  World world;
  world.initialize(10, 10);
  
  auto entity1 = std::make_shared<Worker>();
  auto entity2 = std::make_shared<Worker>();
  auto entity3 = std::make_shared<Warrior>();
  
  world.addEntity(entity1);
  world.addEntity(entity2);
  world.addEntity(entity3);
  
  EXPECT_EQ(entity1->getId(), 1);
  EXPECT_EQ(entity2->getId(), 2);
  EXPECT_EQ(entity3->getId(), 3);
}

TEST(WorldTest, EntityIdUniquenessAcrossManyEntities) {
  World world;
  world.initialize(50, 50);
  
  std::vector<uint64_t> ids;
  for (int i = 0; i < 100; ++i) {
    auto entity = std::make_shared<Worker>();
    world.addEntity(entity);
    ids.push_back(entity->getId());
  }
  
  std::sort(ids.begin(), ids.end());
  auto unique_end = std::unique(ids.begin(), ids.end());
  
  EXPECT_EQ(unique_end, ids.end());
  EXPECT_EQ(ids.size(), 100);
}

TEST(WorldTest, GetEntityById) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(5, 5);
  world.addEntity(worker);
  
  Entity* found = world.getEntity(worker->getId());
  EXPECT_NE(found, nullptr);
  EXPECT_EQ(found->getX(), 5);
  EXPECT_EQ(found->getY(), 5);
  
  const World& const_world = world;
  const Entity* const_found = const_world.getEntity(worker->getId());
  EXPECT_NE(const_found, nullptr);
  
  EXPECT_EQ(world.getEntity(999), nullptr);
}

TEST(WorldTest, RemoveEntity) {
  World world;
  world.initialize(10, 10);
  
  auto entity1 = std::make_shared<Worker>();
  auto entity2 = std::make_shared<Warrior>();
  
  world.addEntity(entity1);
  world.addEntity(entity2);
  
  EXPECT_EQ(world.getEntities().size(), 2);
  
  world.removeEntity(entity1->getId());
  
  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(world.getEntity(entity1->getId()), nullptr);
  EXPECT_NE(world.getEntity(entity2->getId()), nullptr);
}

TEST(WorldTest, RemoveNonExistentEntity) {
  World world;
  world.initialize(10, 10);
  
  auto entity = std::make_shared<Worker>();
  world.addEntity(entity);
  
  EXPECT_NO_THROW(world.removeEntity(999));
  EXPECT_EQ(world.getEntities().size(), 1);
}

TEST(WorldTest, UpdateMovesUnitsAlongPath) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(0, 0);
  worker->setState(UnitState::Moving);
  worker->setPath({{1, 0}, {2, 0}, {3, 0}});
  world.addEntity(worker);
  
  world.update(1);
  
  EXPECT_EQ(worker->getX(), 1);
  EXPECT_EQ(worker->getY(), 0);
  EXPECT_EQ(worker->getPath().size(), 2);
}

TEST(WorldTest, UpdateStopsUnitWhenPathComplete) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(0, 0);
  worker->setState(UnitState::Moving);
  worker->setTarget(1, 0);
  worker->setPath({{1, 0}});
  world.addEntity(worker);
  
  world.update(1);
  
  EXPECT_EQ(worker->getX(), 1);
  EXPECT_EQ(worker->getY(), 0);
  EXPECT_EQ(worker->getPath().size(), 0);
  EXPECT_EQ(worker->getState(), UnitState::Idle);
}

TEST(WorldTest, Combat_WarriorAutoAttacksNearestEnemy) {
  World world;
  world.initialize(20, 20);
  
  auto warrior = std::make_shared<Warrior>();
  warrior->setOwnerId(1);
  warrior->setPosition(5, 5);
  warrior->setState(UnitState::Idle);
  warrior->resetAttackTimer();
  for (int i = 0; i < 10; ++i) warrior->incrementAttackTimer();
  world.addEntity(warrior);
  
  auto enemy = std::make_shared<Warrior>();
  enemy->setOwnerId(2);
  enemy->setPosition(5, 6);
  enemy->setHealth(50);
  world.addEntity(enemy);
  
  world.update(1);
  
  EXPECT_EQ(warrior->getState(), UnitState::Fighting);
  EXPECT_EQ(warrior->getTargetEntityId(), enemy->getId());
  EXPECT_LT(enemy->getHealth(), 50);
}

TEST(WorldTest, Combat_WarriorAttacksInRange) {
  World world;
  world.initialize(20, 20);
  
  auto warrior = std::make_shared<Warrior>();
  warrior->setOwnerId(1);
  warrior->setPosition(5, 5);
  warrior->setState(UnitState::Fighting);
  world.addEntity(warrior);
  
  auto enemy = std::make_shared<Warrior>();
  enemy->setOwnerId(2);
  enemy->setPosition(5, 6);
  enemy->setHealth(100);
  world.addEntity(enemy);
  
  warrior->setTargetEntityId(enemy->getId());
  
  world.update(1);
  world.update(2);
  world.update(3);
  world.update(4);
  world.update(5);
  
  EXPECT_LT(enemy->getHealth(), 100);
}

TEST(WorldTest, Combat_WarriorCannotAttackOutOfRange) {
  World world;
  world.initialize(20, 20);
  
  auto warrior = std::make_shared<Warrior>();
  warrior->setOwnerId(1);
  warrior->setPosition(0, 0);
  warrior->setState(UnitState::Fighting);
  world.addEntity(warrior);
  
  auto enemy = std::make_shared<Warrior>();
  enemy->setOwnerId(2);
  enemy->setPosition(10, 10);
  enemy->setHealth(100);
  world.addEntity(enemy);
  
  warrior->setTargetEntityId(enemy->getId());
  
  world.update(1);
  
  EXPECT_EQ(warrior->getState(), UnitState::Moving);
  EXPECT_EQ(enemy->getHealth(), 100);
}

TEST(WorldTest, Combat_RemovesDeadEntities) {
  World world;
  world.initialize(20, 20);
  
  auto warrior = std::make_shared<Warrior>();
  warrior->setOwnerId(1);
  warrior->setPosition(5, 5);
  world.addEntity(warrior);
  
  auto enemy = std::make_shared<Warrior>();
  enemy->setOwnerId(2);
  enemy->setPosition(5, 6);
  enemy->setHealth(10);
  world.addEntity(enemy);
  
  warrior->setState(UnitState::Fighting);
  warrior->setTargetEntityId(enemy->getId());
  
  for (int i = 0; i < 10; ++i) {
    world.update(i);
  }
  
  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(world.getEntity(enemy->getId()), nullptr);
}

TEST(WorldTest, Resources_WorkerGathersStone) {
  World world;
  world.initialize(20, 20);
  
  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(5, 5);
  world.addEntity(worker);
  
  auto& cell = world.getMap().getCell(8, 5);
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 100;
  cell.setResourceNode(node);
  
  worker->setState(UnitState::Working);
  worker->setTarget(8, 5);
  worker->setPosition(8, 5);
  
  GameState state;
  Player player(1, "Player1", 0);
  state.addPlayer(player);
  
  world.updateResources(state);
  
  EXPECT_GT(worker->getCarriedStone(), 0);
  EXPECT_LT(cell.getResourceNode()->amount, 100);
}

TEST(WorldTest, Resources_WorkerDeliversToMainHall) {
  World world;
  world.initialize(20, 20);
  
  auto hall = std::make_shared<MainHall>();
  hall->setOwnerId(1);
  hall->setPosition(5, 5);
  world.addEntity(hall);
  
  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(5, 5);
  worker->setState(UnitState::Moving);
  worker->setTarget(5, 5);
  worker->addCarriedStone(50);
  world.addEntity(worker);
  
  GameState state;
  Player player(1, "Player1", 0);
  Resources res;
  res.food = 50;
  res.stone = 50;
  player.setResources(res);
  state.addPlayer(player);
  
  world.updateResources(state);
  
  EXPECT_EQ(worker->getCarriedStone(), 0);
  EXPECT_GE(state.getPlayer(1)->getResources().stone, 50);
}

TEST(WorldTest, Resources_DepletedNodeDisappears) {
  World world;
  world.initialize(20, 20);
  
  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(5, 5);
  world.addEntity(worker);
  
  auto& cell = world.getMap().getCell(8, 5);
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 5;
  cell.setResourceNode(node);
  
  worker->setState(UnitState::Working);
  worker->setTarget(8, 5);
  worker->setPosition(8, 5);
  
  GameState state;
  Player player(1, "Player1", 0);
  state.addPlayer(player);
  
  for (int i = 0; i < 3; ++i) {
    world.updateResources(state);
  }
  
  EXPECT_FALSE(cell.hasResource());
}

TEST(WorldTest, FogOfWar_RevealsAroundEntities) {
  World world;
  world.initialize(20, 20);
  
  auto worker = std::make_shared<Worker>();
  worker->setOwnerId(1);
  worker->setPosition(10, 10);
  world.addEntity(worker);
  
  world.updateFogOfWar();
  
  auto& center = world.getMap().getCell(10, 10);
  EXPECT_EQ(center.getVisibility(1), FogVisibility::Visible);
  
  auto& nearby = world.getMap().getCell(12, 10);
  EXPECT_EQ(nearby.getVisibility(1), FogVisibility::Visible);
  
  auto& far = world.getMap().getCell(18, 10);
  EXPECT_EQ(far.getVisibility(1), FogVisibility::Hidden);
}

TEST(WorldTest, FogOfWar_MultiplePlayersIndependent) {
  World world;
  world.initialize(20, 20);
  
  auto player1_unit = std::make_shared<Worker>();
  player1_unit->setOwnerId(1);
  player1_unit->setPosition(5, 5);
  world.addEntity(player1_unit);
  
  auto player2_unit = std::make_shared<Worker>();
  player2_unit->setOwnerId(2);
  player2_unit->setPosition(15, 15);
  world.addEntity(player2_unit);
  
  world.updateFogOfWar();
  
  auto& cell1 = world.getMap().getCell(5, 5);
  EXPECT_EQ(cell1.getVisibility(1), FogVisibility::Visible);
  EXPECT_EQ(cell1.getVisibility(2), FogVisibility::Hidden);
  
  auto& cell2 = world.getMap().getCell(15, 15);
  EXPECT_EQ(cell2.getVisibility(1), FogVisibility::Hidden);
  EXPECT_EQ(cell2.getVisibility(2), FogVisibility::Visible);
}

TEST(WorldTest, DistanceCalculation) {
  World world;
  
  auto entity1 = std::make_shared<Worker>();
  entity1->setPosition(0, 0);
  
  auto entity2 = std::make_shared<Worker>();
  entity2->setPosition(3, 4);
  
  EXPECT_EQ(World::getDistanceSquared(entity1.get(), entity2.get()), 25);
  EXPECT_EQ(World::getDistanceSquared(0, 0, 3, 4), 25);
}
