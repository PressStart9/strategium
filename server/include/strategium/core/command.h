#pragma once

#include <cstdint>
#include <memory>
#include "strategium/core/types.h"

namespace strategium {

class GameState;

class Command {
public:
  Command() = default;
  virtual ~Command() = default;

  uint64_t getId() const { return id_; }
  int getPlayerId() const { return player_id_; }
  CommandTag getTag() const { return tag_; }
  int getTick() const { return tick_; }

  void setId(uint64_t id) { id_ = id; }
  void setPlayerId(int id) { player_id_ = id; }
  void setTag(CommandTag tag) { tag_ = tag; }
  void setTick(int tick) { tick_ = tick; }
  void setGameState(GameState* state) { game_state_ = state; }

  virtual bool validate() const = 0;
  virtual bool execute() = 0;

protected:
  uint64_t id_ = 0;
  int player_id_ = -1;
  CommandTag tag_ = CommandTag::None;
  int tick_ = 0;
  GameState* game_state_ = nullptr;
};

class MoveCommand : public Command {
public:
  MoveCommand() = default;

  uint64_t getUnitId() const { return unit_id_; }
  int getTargetX() const { return target_x_; }
  int getTargetY() const { return target_y_; }

  void setUnitId(uint64_t id) { unit_id_ = id; }
  void setTarget(int x, int y) { target_x_ = x; target_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t unit_id_ = 0;
  int target_x_ = 0;
  int target_y_ = 0;
};

class AttackCommand : public Command {
public:
  AttackCommand() = default;

  uint64_t getAttackerId() const { return attacker_id_; }
  uint64_t getTargetId() const { return target_id_; }

  void setAttackerId(uint64_t id) { attacker_id_ = id; }
  void setTargetId(uint64_t id) { target_id_ = id; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t attacker_id_ = 0;
  uint64_t target_id_ = 0;
};

class BuildCommand : public Command {
public:
  BuildCommand() = default;

  uint64_t getBuilderId() const { return builder_id_; }
  BuildingType getBuildingType() const { return building_type_; }
  int getBuildX() const { return build_x_; }
  int getBuildY() const { return build_y_; }

  void setBuilderId(uint64_t id) { builder_id_ = id; }
  void setBuildingType(BuildingType type) { building_type_ = type; }
  void setBuildPosition(int x, int y) { build_x_ = x; build_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t builder_id_ = 0;
  BuildingType building_type_ = BuildingType::None;
  int build_x_ = 0;
  int build_y_ = 0;
};

class ProduceCommand : public Command {
public:
  ProduceCommand() = default;

  uint64_t getBuildingId() const { return building_id_; }
  UnitType getUnitType() const { return unit_type_; }

  void setBuildingId(uint64_t id) { building_id_ = id; }
  void setUnitType(UnitType type) { unit_type_ = type; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t building_id_ = 0;
  UnitType unit_type_ = UnitType::None;
};

class CancelCommand : public Command {
public:
  CancelCommand() = default;

  uint64_t getCommandIdToCancel() const { return command_id_to_cancel_; }

  void setCommandIdToCancel(uint64_t id) { command_id_to_cancel_ = id; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t command_id_to_cancel_ = 0;
};

class GatherCommand : public Command {
public:
  GatherCommand() = default;

  uint64_t getWorkerId() const { return worker_id_; }
  int getTargetX() const { return target_x_; }
  int getTargetY() const { return target_y_; }

  void setWorkerId(uint64_t id) { worker_id_ = id; }
  void setTarget(int x, int y) { target_x_ = x; target_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t worker_id_ = 0;
  int target_x_ = 0;
  int target_y_ = 0;
};

class DigCommand : public Command {
public:
  DigCommand() = default;

  uint64_t getWorkerId() const { return worker_id_; }
  int getTargetX() const { return target_x_; }
  int getTargetY() const { return target_y_; }

  void setWorkerId(uint64_t id) { worker_id_ = id; }
  void setTarget(int x, int y) { target_x_ = x; target_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t worker_id_ = 0;
  int target_x_ = 0;
  int target_y_ = 0;
};

}  // namespace strategium
