#include <gtest/gtest.h>
#include <memory>
#include "strategium/core/command.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/cancel_command.h"
#include "strategium/commands/gather_command.h"
#include "strategium/commands/dig_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/core/player.h"

using namespace strategium;

class CommandTestBase : public ::testing::Test {
protected:
  GameState state;
  World& world;

  CommandTestBase() : world(state.getWorld()) {}

  void SetUp() override {
    world.initialize(50, 50);
  }

  std::shared_ptr<Worker> createWorker(int owner_id, int x, int y) {
    auto worker = std::make_shared<Worker>();
    worker->setOwnerId(owner_id);
    worker->setPosition(x, y);
    world.addEntity(worker);
    return worker;
  }

  std::shared_ptr<Warrior> createWarrior(int owner_id, int x, int y) {
    auto warrior = std::make_shared<Warrior>();
    warrior->setOwnerId(owner_id);
    warrior->setPosition(x, y);
    world.addEntity(warrior);
    return warrior;
  }

  std::shared_ptr<MainHall> createMainHall(int owner_id, int x, int y) {
    auto hall = std::make_shared<MainHall>();
    hall->setOwnerId(owner_id);
    hall->setPosition(x, y);
    world.addEntity(hall);
    return hall;
  }

  void addPlayer(int id, int food = 100, int stone = 100) {
    Player player(id, "Player" + std::to_string(id), 0);
    Resources res;
    res.food = food;
    res.stone = stone;
    player.setResources(res);
    state.addPlayer(player);
  }
};

TEST_F(CommandTestBase, MoveCommand_Validation) {
  MoveCommand cmd;
  
  cmd.setUnitId(0);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setUnitId(1);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, MoveCommand_ExecuteSuccess) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  MoveCommand cmd;
  cmd.setUnitId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(worker->getState(), UnitState::Moving);
  EXPECT_EQ(worker->getTargetX(), 10);
  EXPECT_EQ(worker->getTargetY(), 10);
  EXPECT_NE(worker->getPath().size(), 0);
}

TEST_F(CommandTestBase, MoveCommand_ExecuteWrongOwner) {
  auto worker = createWorker(2, 5, 5);
  addPlayer(1);
  
  MoveCommand cmd;
  cmd.setUnitId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
  
  EXPECT_EQ(worker->getState(), UnitState::Idle);
}

TEST_F(CommandTestBase, MoveCommand_ExecuteInvalidTarget) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  MoveCommand cmd;
  cmd.setUnitId(worker->getId());
  cmd.setTarget(-100, -100);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, MoveCommand_ExecuteToWall) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  world.getMap().getCell(10, 5).setType(CellType::Wall);
  world.getMap().getCell(10, 5).setPassable(false);
  
  MoveCommand cmd;
  cmd.setUnitId(worker->getId());
  cmd.setTarget(10, 5);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, AttackCommand_Validation) {
  AttackCommand cmd;
  
  cmd.setAttackerId(0);
  cmd.setTargetId(0);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setAttackerId(1);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setTargetId(2);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, AttackCommand_ExecuteSuccess) {
  auto warrior = createWarrior(1, 5, 5);
  auto target = createMainHall(2, 10, 10);
  addPlayer(1);
  
  AttackCommand cmd;
  cmd.setAttackerId(warrior->getId());
  cmd.setTargetId(target->getId());
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(warrior->getState(), UnitState::Fighting);
  EXPECT_EQ(warrior->getTargetEntityId(), target->getId());
}

TEST_F(CommandTestBase, AttackCommand_ExecuteWrongOwner) {
  auto warrior = createWarrior(2, 5, 5);
  auto target = createMainHall(3, 10, 10);
  addPlayer(1);
  
  AttackCommand cmd;
  cmd.setAttackerId(warrior->getId());
  cmd.setTargetId(target->getId());
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
  
  EXPECT_EQ(warrior->getState(), UnitState::Idle);
}

TEST_F(CommandTestBase, AttackCommand_ExecuteNonExistentTarget) {
  auto warrior = createWarrior(1, 5, 5);
  addPlayer(1);
  
  AttackCommand cmd;
  cmd.setAttackerId(warrior->getId());
  cmd.setTargetId(9999);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, BuildCommand_Validation) {
  BuildCommand cmd;
  
  cmd.setBuilderId(0);
  cmd.setBuildingType(BuildingType::None);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setBuilderId(1);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setBuildingType(BuildingType::Wall);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, BuildCommand_ExecuteSuccess_Wall) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1, 100, 100);
  
  BuildCommand cmd;
  cmd.setBuilderId(worker->getId());
  cmd.setBuildingType(BuildingType::Wall);
  cmd.setBuildPosition(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(world.getEntities().size(), 3);
  EXPECT_EQ(world.getMap().getCell(10, 10).getType(), CellType::Building);
  EXPECT_FALSE(world.getMap().getCell(10, 10).isPassable());
  
  Player* player = state.getPlayer(1);
  EXPECT_EQ(player->getResources().stone, 90);
}

TEST_F(CommandTestBase, BuildCommand_ExecuteInsufficientResources) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1, 0, 5);
  
  BuildCommand cmd;
  cmd.setBuilderId(worker->getId());
  cmd.setBuildingType(BuildingType::Wall);
  cmd.setBuildPosition(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
  
  EXPECT_EQ(world.getEntities().size(), 2);
}

TEST_F(CommandTestBase, BuildCommand_ExecuteInvalidPosition) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1, 100, 100);
  
  world.getMap().getCell(10, 10).setType(CellType::Wall);
  world.getMap().getCell(10, 10).setPassable(false);
  
  BuildCommand cmd;
  cmd.setBuilderId(worker->getId());
  cmd.setBuildingType(BuildingType::Wall);
  cmd.setBuildPosition(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, BuildCommand_ExecuteWrongOwner) {
  auto worker = createWorker(2, 5, 5);
  addPlayer(1, 100, 100);
  
  BuildCommand cmd;
  cmd.setBuilderId(worker->getId());
  cmd.setBuildingType(BuildingType::Wall);
  cmd.setBuildPosition(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, BuildCommand_ExecuteStorage) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1, 100, 100);
  
  BuildCommand cmd;
  cmd.setBuilderId(worker->getId());
  cmd.setBuildingType(BuildingType::Storage);
  cmd.setBuildPosition(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  Player* player = state.getPlayer(1);
  EXPECT_EQ(player->getResources().food, 50);
  EXPECT_EQ(player->getResources().stone, 50);
}

TEST_F(CommandTestBase, BuildCommand_ExecuteBarracks) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1, 100, 100);
  
  BuildCommand cmd;
  cmd.setBuilderId(worker->getId());
  cmd.setBuildingType(BuildingType::Barracks);
  cmd.setBuildPosition(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
  
  Player* player = state.getPlayer(1);
  EXPECT_EQ(player->getResources().food, 100);
  EXPECT_EQ(player->getResources().stone, 100);
}

TEST_F(CommandTestBase, ProduceCommand_Validation) {
  ProduceCommand cmd;
  
  cmd.setBuildingId(0);
  cmd.setUnitType(UnitType::None);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setBuildingId(1);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setUnitType(UnitType::Worker);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, ProduceCommand_ExecuteSuccess_Worker) {
  auto hall = createMainHall(1, 5, 5);
  addPlayer(1, 100, 100);
  
  for (int i = 0; i < 10; ++i) {
    hall->update(i);
  }
  
  ProduceCommand cmd;
  cmd.setBuildingId(hall->getId());
  cmd.setUnitType(UnitType::Worker);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(world.getEntities().size(), 3);
  
  Player* player = state.getPlayer(1);
  EXPECT_EQ(player->getResources().food, 50);
}

TEST_F(CommandTestBase, ProduceCommand_ExecuteSuccess_Warrior) {
  auto barracks = std::make_shared<Barracks>();
  barracks->setOwnerId(1);
  barracks->setPosition(5, 5);
  world.addEntity(barracks);
  addPlayer(1, 100, 100);
  
  for (int i = 0; i < 15; ++i) {
    barracks->update(i);
  }
  
  ProduceCommand cmd;
  cmd.setBuildingId(barracks->getId());
  cmd.setUnitType(UnitType::Warrior);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(world.getEntities().size(), 3);
  
  Player* player = state.getPlayer(1);
  EXPECT_EQ(player->getResources().food, 25);
  EXPECT_EQ(player->getResources().stone, 75);
}

TEST_F(CommandTestBase, ProduceCommand_ExecuteOnCooldown) {
  auto hall = createMainHall(1, 5, 5);
  addPlayer(1, 100, 100);
  
  ProduceCommand cmd;
  cmd.setBuildingId(hall->getId());
  cmd.setUnitType(UnitType::Worker);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, ProduceCommand_ExecuteInsufficientResources) {
  auto hall = createMainHall(1, 5, 5);
  addPlayer(1, 25, 0);
  
  for (int i = 0; i < 10; ++i) {
    hall->update(i);
  }
  
  ProduceCommand cmd;
  cmd.setBuildingId(hall->getId());
  cmd.setUnitType(UnitType::Worker);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, ProduceCommand_ExecuteWrongOwner) {
  auto hall = createMainHall(2, 5, 5);
  addPlayer(1, 100, 100);
  
  for (int i = 0; i < 10; ++i) {
    hall->update(i);
  }
  
  ProduceCommand cmd;
  cmd.setBuildingId(hall->getId());
  cmd.setUnitType(UnitType::Worker);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, GatherCommand_Validation) {
  GatherCommand cmd;
  
  cmd.setWorkerId(0);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setWorkerId(1);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, GatherCommand_ExecuteSuccess) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  auto& cell = world.getMap().getCell(10, 10);
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 100;
  cell.setResourceNode(node);
  
  GatherCommand cmd;
  cmd.setWorkerId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(worker->getState(), UnitState::Working);
  EXPECT_EQ(worker->getTargetX(), 10);
  EXPECT_EQ(worker->getTargetY(), 10);
}

TEST_F(CommandTestBase, GatherCommand_ExecuteNoResource) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  auto& cell = world.getMap().getCell(10, 10);
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  
  GatherCommand cmd;
  cmd.setWorkerId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, GatherCommand_ExecuteWrongOwner) {
  auto worker = createWorker(2, 5, 5);
  addPlayer(1);
  
  auto& cell = world.getMap().getCell(10, 10);
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 100;
  cell.setResourceNode(node);
  
  GatherCommand cmd;
  cmd.setWorkerId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, DigCommand_Validation) {
  DigCommand cmd;
  
  cmd.setWorkerId(0);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setWorkerId(1);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, DigCommand_ExecuteSuccess) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  auto& cell = world.getMap().getCell(10, 10);
  cell.setType(CellType::Wall);
  cell.setPassable(false);
  cell.setDurability(100);
  
  DigCommand cmd;
  cmd.setWorkerId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(worker->getState(), UnitState::Working);
}

TEST_F(CommandTestBase, DigCommand_ExecuteNoWall) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  DigCommand cmd;
  cmd.setWorkerId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, DigCommand_ExecuteWrongOwner) {
  auto worker = createWorker(2, 5, 5);
  addPlayer(1);
  
  auto& cell = world.getMap().getCell(10, 10);
  cell.setType(CellType::Wall);
  cell.setPassable(false);
  cell.setDurability(100);
  
  DigCommand cmd;
  cmd.setWorkerId(worker->getId());
  cmd.setTarget(10, 10);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
}

TEST_F(CommandTestBase, CancelCommand_Validation) {
  CancelCommand cmd;
  
  cmd.setCommandIdToCancel(0);
  EXPECT_FALSE(cmd.validate());
  
  cmd.setCommandIdToCancel(1);
  EXPECT_TRUE(cmd.validate());
}

TEST_F(CommandTestBase, CancelCommand_ExecuteSuccess) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  worker->setCurrentCommandId(42);
  worker->setState(UnitState::Moving);
  worker->setTarget(10, 10);
  
  CancelCommand cmd;
  cmd.setCommandIdToCancel(42);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_TRUE(cmd.execute());
  
  EXPECT_EQ(worker->getState(), UnitState::Idle);
  EXPECT_EQ(worker->getCurrentCommandId(), -1);
  EXPECT_EQ(worker->getTargetX(), -1);
  EXPECT_EQ(worker->getTargetY(), -1);
}

TEST_F(CommandTestBase, CancelCommand_ExecuteNoMatchingCommand) {
  auto worker = createWorker(1, 5, 5);
  addPlayer(1);
  
  worker->setCurrentCommandId(42);
  
  CancelCommand cmd;
  cmd.setCommandIdToCancel(99);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
  
  EXPECT_EQ(worker->getCurrentCommandId(), 42);
}

TEST_F(CommandTestBase, CancelCommand_ExecuteWrongOwner) {
  auto worker = createWorker(2, 5, 5);
  addPlayer(1);
  
  worker->setCurrentCommandId(42);
  
  CancelCommand cmd;
  cmd.setCommandIdToCancel(42);
  cmd.setPlayerId(1);
  cmd.setGameState(&state);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_FALSE(cmd.execute());
  
  EXPECT_EQ(worker->getCurrentCommandId(), 42);
}

TEST(CommandPolymorphismTest, CommandTagIdentification) {
  MoveCommand move;
  move.setTag(CommandTag::Move);
  EXPECT_EQ(move.getTag(), CommandTag::Move);
  
  AttackCommand attack;
  attack.setTag(CommandTag::Attack);
  EXPECT_EQ(attack.getTag(), CommandTag::Attack);
  
  BuildCommand build;
  build.setTag(CommandTag::Build);
  EXPECT_EQ(build.getTag(), CommandTag::Build);
  
  ProduceCommand produce;
  produce.setTag(CommandTag::Produce);
  EXPECT_EQ(produce.getTag(), CommandTag::Produce);
  
  GatherCommand gather;
  gather.setTag(CommandTag::Gather);
  EXPECT_EQ(gather.getTag(), CommandTag::Gather);
  
  DigCommand dig;
  dig.setTag(CommandTag::Dig);
  EXPECT_EQ(dig.getTag(), CommandTag::Dig);
  
  CancelCommand cancel;
  cancel.setTag(CommandTag::Cancel);
  EXPECT_EQ(cancel.getTag(), CommandTag::Cancel);
}

TEST(CommandPolymorphismTest, CommandPointerPolymorphism) {
  std::vector<std::unique_ptr<Command>> commands;
  
  auto move = std::make_unique<MoveCommand>();
  move->setUnitId(1);
  move->setTag(CommandTag::Move);
  commands.push_back(std::move(move));
  
  auto attack = std::make_unique<AttackCommand>();
  attack->setAttackerId(1);
  attack->setTargetId(2);
  attack->setTag(CommandTag::Attack);
  commands.push_back(std::move(attack));
  
  EXPECT_EQ(commands[0]->getTag(), CommandTag::Move);
  EXPECT_EQ(commands[1]->getTag(), CommandTag::Attack);
}
