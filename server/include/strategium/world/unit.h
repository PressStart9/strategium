#pragma once

#include "strategium/core/entity.h"
#include "strategium/core/types.h"
#include <vector>

namespace strategium {

class Unit : public Entity {
public:
  Unit() = default;

  UnitType getUnitType() const { return unit_type_; }
  UnitState getState() const { return state_; }
  float getSpeed() const { return speed_; }
  int getCurrentCommandId() const { return current_command_id_; }
  int getTargetX() const { return target_x_; }
  int getTargetY() const { return target_y_; }
  uint64_t getTargetEntityId() const { return target_entity_id_; }
  const std::vector<std::pair<int, int>>& getPath() const { return path_; }

  void setUnitType(UnitType type) { unit_type_ = type; }
  void setState(UnitState state) { state_ = state; }
  void setSpeed(float speed) { speed_ = speed; }
  void setCurrentCommandId(int id) { current_command_id_ = id; }
  void setTarget(int x, int y) { target_x_ = x; target_y_ = y; }
  void setTargetEntityId(uint64_t id) { target_entity_id_ = id; }
  void setPath(const std::vector<std::pair<int, int>>& path) { path_ = path; }
  void clearPath() { path_.clear(); }
  void clearTarget() { target_x_ = -1; target_y_ = -1; target_entity_id_ = 0; }

  void update(int tick) override;
  bool hasReachedTarget() const;
  void moveToNextPathCell();
  int getDamage() const { return damage_; }

protected:
  UnitType unit_type_ = UnitType::None;
  UnitState state_ = UnitState::Idle;
  float speed_ = 1.0f;
  int current_command_id_ = -1;
  int target_x_ = -1;
  int target_y_ = -1;
  uint64_t target_entity_id_ = 0;
  std::vector<std::pair<int, int>> path_;
  int damage_ = 5;
};

class Worker : public Unit {
public:
  Worker();

  int getCarriedFood() const { return carried_food_; }
  int getCarriedStone() const { return carried_stone_; }
  int getCarryCapacity() const { return carry_capacity_; }
  int getResourceTargetX() const { return resource_target_x_; }
  int getResourceTargetY() const { return resource_target_y_; }

  void setCarriedFood(int amount) { carried_food_ = amount; }
  void setCarriedStone(int amount) { carried_stone_ = amount; }
  void setResourceTarget(int x, int y) { resource_target_x_ = x; resource_target_y_ = y; }
  void clearResourceTarget() { resource_target_x_ = -1; resource_target_y_ = -1; }
  void addCarriedFood(int amount);
  void addCarriedStone(int amount);
  void clearCarried();

  void update(int tick) override;
  bool canCarryMore() const;

private:
  int carried_food_ = 0;
  int carried_stone_ = 0;
  int carry_capacity_ = 10;
  int resource_target_x_ = -1;
  int resource_target_y_ = -1;
};

class Warrior : public Unit {
public:
  Warrior();

  int getDamage() const { return damage_; }
  int getAttackRange() const { return attack_range_; }
  int getAttackCooldown() const { return attack_cooldown_; }
  int getTicksSinceLastAttack() const { return ticks_since_last_attack_; }

  void setDamage(int damage) { damage_ = damage; }
  void setAttackRange(int range) { attack_range_ = range; }
  void resetAttackTimer() { ticks_since_last_attack_ = 0; }
  void incrementAttackTimer() { ++ticks_since_last_attack_; }

  bool canAttack() const;
  void update(int tick) override;

private:
  int damage_ = 10;
  int attack_range_ = 1;
  int attack_cooldown_ = 5;
  int ticks_since_last_attack_ = 0;
};

}  // namespace strategium
