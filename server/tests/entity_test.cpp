#include <gtest/gtest.h>
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include <fstream>
#include <algorithm>
#include <vector>

using namespace strategium;

TEST(EntityTest, DefaultConstructor) {
  Entity* entity = nullptr;
  
  class TestEntity : public Entity {
  public:
    void update(int tick) override { (void)tick; }
  };
  
  TestEntity test_entity;
  EXPECT_EQ(test_entity.getId(), 0);
  EXPECT_EQ(test_entity.getType(), EntityType::None);
  EXPECT_EQ(test_entity.getOwnerId(), -1);
  EXPECT_EQ(test_entity.getX(), 0);
  EXPECT_EQ(test_entity.getY(), 0);
  EXPECT_EQ(test_entity.getHealth(), 100);
  EXPECT_EQ(test_entity.getMaxHealth(), 100);
}

TEST(EntityTest, SetOwnerId) {
  class TestEntity : public Entity {
  public:
    void update(int tick) override { (void)tick; }
  };
  
  TestEntity entity;
  entity.setOwnerId(5);
  EXPECT_EQ(entity.getOwnerId(), 5);
}

TEST(EntityTest, SetPosition) {
  class TestEntity : public Entity {
  public:
    void update(int tick) override { (void)tick; }
  };
  
  TestEntity entity;
  entity.setPosition(10, 20);
  EXPECT_EQ(entity.getX(), 10);
  EXPECT_EQ(entity.getY(), 20);
}

TEST(EntityTest, SetHealth) {
  class TestEntity : public Entity {
  public:
    void update(int tick) override { (void)tick; }
  };
  
  TestEntity entity;
  entity.setHealth(50);
  EXPECT_EQ(entity.getHealth(), 50);
}

TEST(EntityTest, SetId) {
  class TestEntity : public Entity {
  public:
    void update(int tick) override { (void)tick; }
  };
  
  TestEntity entity;
  entity.setId(42);
  EXPECT_EQ(entity.getId(), 42);
}

TEST(WorldTest, DefaultConstructor) {
  World world;
  EXPECT_EQ(world.getMap().getWidth(), 0);
  EXPECT_EQ(world.getMap().getHeight(), 0);
}

TEST(WorldTest, Initialize) {
  World world;
  world.initialize(30, 20);
  
  EXPECT_EQ(world.getMap().getWidth(), 30);
  EXPECT_EQ(world.getMap().getHeight(), 20);
}

TEST(WorldTest, AddEntity) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(5, 5);
  
  world.addEntity(worker);
  
  EXPECT_EQ(world.getEntities().size(), 1);
  EXPECT_EQ(worker->getId(), 1);
}

TEST(WorldTest, AddMultipleEntities) {
  World world;
  world.initialize(10, 10);
  
  auto worker1 = std::make_shared<Worker>();
  auto worker2 = std::make_shared<Worker>();
  auto warrior = std::make_shared<Warrior>();
  
  world.addEntity(worker1);
  world.addEntity(worker2);
  world.addEntity(warrior);
  
  EXPECT_EQ(world.getEntities().size(), 3);
  EXPECT_EQ(worker1->getId(), 1);
  EXPECT_EQ(worker2->getId(), 2);
  EXPECT_EQ(warrior->getId(), 3);
}

TEST(WorldTest, RemoveEntity) {
  World world;
  world.initialize(10, 10);

  auto worker1 = std::make_shared<Worker>();
  auto worker2 = std::make_shared<Worker>();
  auto worker3 = std::make_shared<Worker>();

  world.addEntity(worker1);
  world.addEntity(worker2);
  world.addEntity(worker3);

  uint64_t removed_id = worker2->getId();
  world.removeEntity(removed_id);

  EXPECT_EQ(world.getEntities().size(), 2);
  EXPECT_EQ(world.getEntity(removed_id), nullptr);
}

TEST(WorldTest, RemoveNonExistentEntity) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  world.addEntity(worker);
  
  world.removeEntity(999);
  
  EXPECT_EQ(world.getEntities().size(), 1);
}

TEST(WorldTest, GetEntity) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  worker->setPosition(5, 5);
  world.addEntity(worker);
  
  Entity* entity = world.getEntity(worker->getId());
  EXPECT_NE(entity, nullptr);
  EXPECT_EQ(entity->getX(), 5);
  EXPECT_EQ(entity->getY(), 5);
}

TEST(WorldTest, GetEntityConst) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  world.addEntity(worker);
  
  const World& const_world = world;
  const Entity* entity = const_world.getEntity(worker->getId());
  EXPECT_NE(entity, nullptr);
}

TEST(WorldTest, GetNonExistentEntity) {
  World world;
  world.initialize(10, 10);
  
  EXPECT_EQ(world.getEntity(999), nullptr);
}

TEST(WorldTest, Update) {
  World world;
  world.initialize(10, 10);
  
  auto worker = std::make_shared<Worker>();
  world.addEntity(worker);
  
  world.update(1);
  
  EXPECT_EQ(world.getEntities().size(), 1);
}

TEST(WorldTest, AddBuilding) {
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

TEST(WorldTest, RemoveAllEntities) {
  World world;
  world.initialize(10, 10);
  
  auto entity1 = std::make_shared<Worker>();
  auto entity2 = std::make_shared<Worker>();
  
  world.addEntity(entity1);
  world.addEntity(entity2);
  
  world.removeEntity(entity1->getId());
  world.removeEntity(entity2->getId());
  
  EXPECT_EQ(world.getEntities().size(), 0);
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
