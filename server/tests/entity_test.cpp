#include <gtest/gtest.h>
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include <fstream>
#include <algorithm>
#include <vector>

using namespace strategium;

class TestEntity : public Entity {
public:
  void update(int tick) override { (void)tick; }
};

TEST(EntityTest, BasicProperties) {
  TestEntity entity;
  EXPECT_EQ(entity.getId(), 0);
  EXPECT_EQ(entity.getType(), EntityType::None);
  EXPECT_EQ(entity.getOwnerId(), -1);
  EXPECT_EQ(entity.getX(), 0);
  EXPECT_EQ(entity.getY(), 0);
  EXPECT_EQ(entity.getHealth(), 100);
  EXPECT_EQ(entity.getMaxHealth(), 100);

  entity.setId(42);
  entity.setOwnerId(5);
  entity.setPosition(10, 20);
  entity.setHealth(50);

  EXPECT_EQ(entity.getId(), 42);
  EXPECT_EQ(entity.getOwnerId(), 5);
  EXPECT_EQ(entity.getX(), 10);
  EXPECT_EQ(entity.getY(), 20);
  EXPECT_EQ(entity.getHealth(), 50);
}

TEST(WorldTest, Initialization) {
  World world;
  EXPECT_EQ(world.getMap().getWidth(), 0);
  EXPECT_EQ(world.getMap().getHeight(), 0);

  world.initialize(30, 20);
  EXPECT_EQ(world.getMap().getWidth(), 30);
  EXPECT_EQ(world.getMap().getHeight(), 20);
}

TEST(WorldTest, EntityManagement) {
  World world;
  world.initialize(10, 10);

  auto worker1 = std::make_shared<Worker>();
  auto worker2 = std::make_shared<Worker>();
  auto warrior = std::make_shared<Warrior>();

  worker1->setPosition(5, 5);
  worker2->setPosition(6, 6);
  warrior->setPosition(7, 7);

  world.addEntity(worker1);
  world.addEntity(worker2);
  world.addEntity(warrior);

  EXPECT_EQ(world.getEntities().size(), 3);
  EXPECT_EQ(worker1->getId(), 1);
  EXPECT_EQ(worker2->getId(), 2);
  EXPECT_EQ(warrior->getId(), 3);

  Entity* entity = world.getEntity(worker1->getId());
  EXPECT_NE(entity, nullptr);
  EXPECT_EQ(entity->getX(), 5);
  EXPECT_EQ(entity->getY(), 5);

  const World& const_world = world;
  const Entity* const_entity = const_world.getEntity(worker2->getId());
  EXPECT_NE(const_entity, nullptr);

  EXPECT_EQ(world.getEntity(999), nullptr);

  uint64_t removed_id = worker2->getId();
  world.removeEntity(removed_id);

  EXPECT_EQ(world.getEntities().size(), 2);
  EXPECT_EQ(world.getEntity(removed_id), nullptr);

  world.removeEntity(999);
  EXPECT_EQ(world.getEntities().size(), 2);
}

TEST(WorldTest, BuildingManagement) {
  World world;
  world.initialize(10, 10);

  auto hall = std::make_shared<MainHall>();
  hall->setPosition(0, 0);
  world.addEntity(hall);

  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(hall->getBuildingType(), BuildingType::MainHall);
}

TEST(WorldTest, MixedEntities) {
  World world;
  world.initialize(20, 20);

  auto hall = std::make_shared<MainHall>();
  hall->setPosition(0, 0);

  auto worker = std::make_shared<Worker>();
  worker->setPosition(5, 5);

  auto warrior = std::make_shared<Warrior>();
  warrior->setPosition(10, 10);

  auto barracks = std::make_shared<Barracks>();
  barracks->setPosition(15, 15);

  world.addEntity(hall);
  world.addEntity(worker);
  world.addEntity(warrior);
  world.addEntity(barracks);

  EXPECT_EQ(world.getEntities().size(), 4);
}

TEST(WorldTest, Update) {
  World world;
  world.initialize(10, 10);

  auto worker = std::make_shared<Worker>();
  world.addEntity(worker);

  world.update(1);
  EXPECT_EQ(world.getEntities().size(), 1);
}

TEST(WorldTest, EntityIdUniqueness) {
  World world;
  world.initialize(10, 10);

  std::vector<uint64_t> ids;
  for (int i = 0; i < 100; ++i) {
    auto entity = std::make_shared<Worker>();
    world.addEntity(entity);
    ids.push_back(entity->getId());
  }

  std::sort(ids.begin(), ids.end());
  auto unique_end = std::unique(ids.begin(), ids.end());

  EXPECT_EQ(unique_end, ids.end());
}

TEST(WorldTest, LoadMap) {
  std::ofstream file("test_world_map.txt");
  file << "5 5\n";
  file << ".....\n";
  file << ".....\n";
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
