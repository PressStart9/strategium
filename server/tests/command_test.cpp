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

TEST(MoveCommandTest, DefaultConstructor) {
  MoveCommand cmd;
  
  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getUnitId(), 0);
}

TEST(MoveCommandTest, SetUnitId) {
  MoveCommand cmd;
  cmd.setUnitId(42);
  
  EXPECT_EQ(cmd.getUnitId(), 42);
}

TEST(MoveCommandTest, SetTarget) {
  MoveCommand cmd;
  cmd.setTarget(10, 20);
  
  EXPECT_EQ(cmd.getTargetX(), 10);
  EXPECT_EQ(cmd.getTargetY(), 20);
}

TEST(MoveCommandTest, SetPlayerId) {
  MoveCommand cmd;
  cmd.setPlayerId(1);
  
  EXPECT_EQ(cmd.getPlayerId(), 1);
}

TEST(MoveCommandTest, SetTag) {
  MoveCommand cmd;
  cmd.setTag(CommandTag::Move);
  
  EXPECT_EQ(cmd.getTag(), CommandTag::Move);
}

TEST(MoveCommandTest, SetTick) {
  MoveCommand cmd;
  cmd.setTick(5);
  
  EXPECT_EQ(cmd.getTick(), 5);
}

TEST(MoveCommandTest, ValidateValid) {
  MoveCommand cmd;
  cmd.setUnitId(1);
  
  EXPECT_TRUE(cmd.validate());
}

TEST(MoveCommandTest, ValidateInvalid) {
  MoveCommand cmd;
  
  EXPECT_FALSE(cmd.validate());
}

TEST(MoveCommandTest, Execute) {
  MoveCommand cmd;
  cmd.setUnitId(1);
  cmd.setTarget(5, 5);
  
  EXPECT_NO_THROW(cmd.execute());
}

TEST(AttackCommandTest, DefaultConstructor) {
  AttackCommand cmd;
  
  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getAttackerId(), 0);
  EXPECT_EQ(cmd.getTargetId(), 0);
}

TEST(AttackCommandTest, SetAttackerId) {
  AttackCommand cmd;
  cmd.setAttackerId(42);
  
  EXPECT_EQ(cmd.getAttackerId(), 42);
}

TEST(AttackCommandTest, SetTargetId) {
  AttackCommand cmd;
  cmd.setTargetId(100);
  
  EXPECT_EQ(cmd.getTargetId(), 100);
}

TEST(AttackCommandTest, ValidateValid) {
  AttackCommand cmd;
  cmd.setAttackerId(1);
  cmd.setTargetId(2);
  
  EXPECT_TRUE(cmd.validate());
}

TEST(AttackCommandTest, ValidateInvalidNoAttacker) {
  AttackCommand cmd;
  cmd.setTargetId(2);
  
  EXPECT_FALSE(cmd.validate());
}

TEST(AttackCommandTest, ValidateInvalidNoTarget) {
  AttackCommand cmd;
  cmd.setAttackerId(1);
  
  EXPECT_FALSE(cmd.validate());
}

TEST(AttackCommandTest, ValidateInvalidEmpty) {
  AttackCommand cmd;
  
  EXPECT_FALSE(cmd.validate());
}

TEST(AttackCommandTest, Execute) {
  AttackCommand cmd;
  cmd.setAttackerId(1);
  cmd.setTargetId(2);
  
  EXPECT_NO_THROW(cmd.execute());
}

TEST(BuildCommandTest, DefaultConstructor) {
  BuildCommand cmd;
  
  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getBuilderId(), 0);
  EXPECT_EQ(cmd.getBuildingType(), BuildingType::None);
}

TEST(BuildCommandTest, SetBuilderId) {
  BuildCommand cmd;
  cmd.setBuilderId(42);
  
  EXPECT_EQ(cmd.getBuilderId(), 42);
}

TEST(BuildCommandTest, SetBuildingType) {
  BuildCommand cmd;
  cmd.setBuildingType(BuildingType::Wall);
  
  EXPECT_EQ(cmd.getBuildingType(), BuildingType::Wall);
}

TEST(BuildCommandTest, SetBuildPosition) {
  BuildCommand cmd;
  cmd.setBuildPosition(10, 20);
  
  EXPECT_EQ(cmd.getBuildX(), 10);
  EXPECT_EQ(cmd.getBuildY(), 20);
}

TEST(BuildCommandTest, ValidateValid) {
  BuildCommand cmd;
  cmd.setBuilderId(1);
  cmd.setBuildingType(BuildingType::Wall);
  
  EXPECT_TRUE(cmd.validate());
}

TEST(BuildCommandTest, ValidateInvalidNoBuilder) {
  BuildCommand cmd;
  cmd.setBuildingType(BuildingType::Wall);
  
  EXPECT_FALSE(cmd.validate());
}

TEST(BuildCommandTest, ValidateInvalidNoBuildingType) {
  BuildCommand cmd;
  cmd.setBuilderId(1);
  
  EXPECT_FALSE(cmd.validate());
}

TEST(BuildCommandTest, ValidateInvalidEmpty) {
  BuildCommand cmd;
  
  EXPECT_FALSE(cmd.validate());
}

TEST(BuildCommandTest, Execute) {
  BuildCommand cmd;
  cmd.setBuilderId(1);
  cmd.setBuildingType(BuildingType::Storage);
  cmd.setBuildPosition(5, 5);
  
  EXPECT_NO_THROW(cmd.execute());
}

TEST(BuildCommandTest, AllBuildingTypes) {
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

TEST(ProduceCommandTest, DefaultConstructor) {
  ProduceCommand cmd;
  
  EXPECT_EQ(cmd.getId(), 0);
  EXPECT_EQ(cmd.getPlayerId(), -1);
  EXPECT_EQ(cmd.getTag(), CommandTag::None);
  EXPECT_EQ(cmd.getBuildingId(), 0);
  EXPECT_EQ(cmd.getUnitType(), UnitType::None);
}

TEST(ProduceCommandTest, SetBuildingId) {
  ProduceCommand cmd;
  cmd.setBuildingId(42);
  
  EXPECT_EQ(cmd.getBuildingId(), 42);
}

TEST(ProduceCommandTest, SetUnitType) {
  ProduceCommand cmd;
  cmd.setUnitType(UnitType::Worker);
  
  EXPECT_EQ(cmd.getUnitType(), UnitType::Worker);
}

TEST(ProduceCommandTest, ValidateValidWorker) {
  ProduceCommand cmd;
  cmd.setBuildingId(1);
  cmd.setUnitType(UnitType::Worker);
  
  EXPECT_TRUE(cmd.validate());
}

TEST(ProduceCommandTest, ValidateValidWarrior) {
  ProduceCommand cmd;
  cmd.setBuildingId(1);
  cmd.setUnitType(UnitType::Warrior);
  
  EXPECT_TRUE(cmd.validate());
}

TEST(ProduceCommandTest, ValidateInvalidNoBuilding) {
  ProduceCommand cmd;
  cmd.setUnitType(UnitType::Worker);
  
  EXPECT_FALSE(cmd.validate());
}

TEST(ProduceCommandTest, ValidateInvalidNoUnitType) {
  ProduceCommand cmd;
  cmd.setBuildingId(1);
  
  EXPECT_FALSE(cmd.validate());
}

TEST(ProduceCommandTest, ValidateInvalidEmpty) {
  ProduceCommand cmd;
  
  EXPECT_FALSE(cmd.validate());
}

TEST(ProduceCommandTest, Execute) {
  ProduceCommand cmd;
  cmd.setBuildingId(1);
  cmd.setUnitType(UnitType::Warrior);
  
  EXPECT_NO_THROW(cmd.execute());
}

TEST(CommandTest, SetId) {
  MoveCommand cmd;
  cmd.setId(100);

  EXPECT_EQ(cmd.getId(), 100);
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

TEST(CommandTest, NegativeCoordinates) {
  MoveCommand cmd;
  cmd.setUnitId(1);
  cmd.setTarget(-10, -20);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_EQ(cmd.getTargetX(), -10);
  EXPECT_EQ(cmd.getTargetY(), -20);
}

TEST(CommandTest, MaxIntCoordinates) {
  MoveCommand cmd;
  cmd.setUnitId(1);
  cmd.setTarget(2147483647, 2147483647);
  
  EXPECT_TRUE(cmd.validate());
  EXPECT_EQ(cmd.getTargetX(), 2147483647);
  EXPECT_EQ(cmd.getTargetY(), 2147483647);
}

TEST(CommandTest, ZeroUnitId) {
  MoveCommand cmd;
  EXPECT_FALSE(cmd.validate());
}

TEST(CommandTest, MaxUint64Id) {
  MoveCommand cmd;
  cmd.setUnitId(18446744073709551615ULL);
  
  EXPECT_TRUE(cmd.validate());
}
