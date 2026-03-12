#include <gtest/gtest.h>
#include "strategium/core/command.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/cancel_command.h"
#include "strategium/commands/gather_command.h"
#include "strategium/commands/dig_command.h"

using namespace strategium;

TEST(MoveCommandTest, BasicOperations) {
  MoveCommand cmd;

  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getUnitId(), 0);

  cmd.setUnitId(42);
  cmd.setTarget(10, 20);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Move);
  cmd.setTick(5);
  cmd.setId(100);

  EXPECT_EQ(cmd.getUnitId(), 42);
  EXPECT_EQ(cmd.getTargetX(), 10);
  EXPECT_EQ(cmd.getTargetY(), 20);
  EXPECT_EQ(cmd.getPlayerId(), 1);
  EXPECT_EQ(cmd.getTag(), CommandTag::Move);
  EXPECT_EQ(cmd.getTick(), 5);
  EXPECT_EQ(cmd.getId(), 100);
}

TEST(MoveCommandTest, Validation) {
  MoveCommand valid_cmd;
  valid_cmd.setUnitId(1);
  EXPECT_TRUE(valid_cmd.validate());

  MoveCommand invalid_cmd;
  EXPECT_FALSE(invalid_cmd.validate());

  MoveCommand negative_cmd;
  negative_cmd.setUnitId(1);
  negative_cmd.setTarget(-10, -20);
  EXPECT_TRUE(negative_cmd.validate());
  EXPECT_EQ(negative_cmd.getTargetX(), -10);
  EXPECT_EQ(negative_cmd.getTargetY(), -20);

  MoveCommand max_cmd;
  max_cmd.setUnitId(1);
  max_cmd.setTarget(2147483647, 2147483647);
  EXPECT_TRUE(max_cmd.validate());

  MoveCommand max_id_cmd;
  max_id_cmd.setUnitId(18446744073709551615ULL);
  EXPECT_TRUE(max_id_cmd.validate());
}

TEST(MoveCommandTest, Execute) {
  MoveCommand cmd;
  cmd.setUnitId(1);
  cmd.setTarget(5, 5);
  EXPECT_NO_THROW(cmd.execute());
}

TEST(AttackCommandTest, BasicOperations) {
  AttackCommand cmd;

  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getAttackerId(), 0);
  EXPECT_EQ(cmd.getTargetId(), 0);

  cmd.setAttackerId(42);
  cmd.setTargetId(100);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Attack);

  EXPECT_EQ(cmd.getAttackerId(), 42);
  EXPECT_EQ(cmd.getTargetId(), 100);
}

TEST(AttackCommandTest, Validation) {
  AttackCommand valid_cmd;
  valid_cmd.setAttackerId(1);
  valid_cmd.setTargetId(2);
  EXPECT_TRUE(valid_cmd.validate());

  AttackCommand no_attacker;
  no_attacker.setTargetId(2);
  EXPECT_FALSE(no_attacker.validate());

  AttackCommand no_target;
  no_target.setAttackerId(1);
  EXPECT_FALSE(no_target.validate());

  AttackCommand empty;
  EXPECT_FALSE(empty.validate());
}

TEST(AttackCommandTest, Execute) {
  AttackCommand cmd;
  cmd.setAttackerId(1);
  cmd.setTargetId(2);
  EXPECT_NO_THROW(cmd.execute());
}

TEST(BuildCommandTest, BasicOperations) {
  BuildCommand cmd;

  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getBuilderId(), 0);
  EXPECT_EQ(cmd.getBuildingType(), BuildingType::None);

  cmd.setBuilderId(42);
  cmd.setBuildingType(BuildingType::Wall);
  cmd.setBuildPosition(10, 20);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Build);

  EXPECT_EQ(cmd.getBuilderId(), 42);
  EXPECT_EQ(cmd.getBuildingType(), BuildingType::Wall);
  EXPECT_EQ(cmd.getBuildX(), 10);
  EXPECT_EQ(cmd.getBuildY(), 20);
}

TEST(BuildCommandTest, Validation) {
  BuildCommand valid_cmd;
  valid_cmd.setBuilderId(1);
  valid_cmd.setBuildingType(BuildingType::Wall);
  EXPECT_TRUE(valid_cmd.validate());

  BuildCommand no_builder;
  no_builder.setBuildingType(BuildingType::Wall);
  EXPECT_FALSE(no_builder.validate());

  BuildCommand no_building;
  no_building.setBuilderId(1);
  EXPECT_FALSE(no_building.validate());

  BuildCommand empty;
  EXPECT_FALSE(empty.validate());

  BuildCommand cmd;
  cmd.setBuilderId(1);

  cmd.setBuildingType(BuildingType::MainHall);
  EXPECT_TRUE(cmd.validate());

  cmd.setBuildingType(BuildingType::Wall);
  EXPECT_TRUE(cmd.validate());

  cmd.setBuildingType(BuildingType::Storage);
  EXPECT_TRUE(cmd.validate());

  cmd.setBuildingType(BuildingType::Barracks);
  EXPECT_TRUE(cmd.validate());
}

TEST(BuildCommandTest, Execute) {
  BuildCommand cmd;
  cmd.setBuilderId(1);
  cmd.setBuildingType(BuildingType::Storage);
  cmd.setBuildPosition(5, 5);
  EXPECT_NO_THROW(cmd.execute());
}

TEST(ProduceCommandTest, BasicOperations) {
  ProduceCommand cmd;

  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getBuildingId(), 0);
  EXPECT_EQ(cmd.getUnitType(), UnitType::None);

  cmd.setBuildingId(42);
  cmd.setUnitType(UnitType::Worker);
  cmd.setPlayerId(1);
  cmd.setTag(CommandTag::Produce);

  EXPECT_EQ(cmd.getBuildingId(), 42);
  EXPECT_EQ(cmd.getUnitType(), UnitType::Worker);
}

TEST(ProduceCommandTest, Validation) {
  ProduceCommand valid_worker;
  valid_worker.setBuildingId(1);
  valid_worker.setUnitType(UnitType::Worker);
  EXPECT_TRUE(valid_worker.validate());

  ProduceCommand valid_warrior;
  valid_warrior.setBuildingId(1);
  valid_warrior.setUnitType(UnitType::Warrior);
  EXPECT_TRUE(valid_warrior.validate());

  ProduceCommand no_building;
  no_building.setUnitType(UnitType::Worker);
  EXPECT_FALSE(no_building.validate());

  ProduceCommand no_unit;
  no_unit.setBuildingId(1);
  EXPECT_FALSE(no_unit.validate());

  ProduceCommand empty;
  EXPECT_FALSE(empty.validate());
}

TEST(ProduceCommandTest, Execute) {
  ProduceCommand cmd;
  cmd.setBuildingId(1);
  cmd.setUnitType(UnitType::Warrior);
  EXPECT_NO_THROW(cmd.execute());
}

TEST(CommandTest, Polymorphism) {
  auto move_cmd = std::make_unique<MoveCommand>();
  move_cmd->setUnitId(1);
  move_cmd->setTag(CommandTag::Move);
  EXPECT_EQ(move_cmd->getTag(), CommandTag::Move);
  EXPECT_TRUE(move_cmd->validate());

  auto attack_cmd = std::make_unique<AttackCommand>();
  attack_cmd->setAttackerId(1);
  attack_cmd->setTargetId(2);
  attack_cmd->setTag(CommandTag::Attack);
  EXPECT_EQ(attack_cmd->getTag(), CommandTag::Attack);
  EXPECT_TRUE(attack_cmd->validate());
}
