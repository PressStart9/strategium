#include "strategium/world/unit.h"
#include "strategium/world/world.h"
#include "strategium/world/pathfinding.h"
#include "strategium/game/game_state.h"

namespace strategium {

void Unit::update(int tick) {
  (void)tick;
  if (state_ == UnitState::Moving && !path_.empty()) {
    moveToNextPathCell();
  }
}

bool Unit::hasReachedTarget() const {
  return x_ == target_x_ && y_ == target_y_;
}

void Unit::moveToNextPathCell() {
  if (!path_.empty()) {
    auto next = path_.front();
    path_.erase(path_.begin());
    x_ = next.first;
    y_ = next.second;
    if (path_.empty() && hasReachedTarget()) {
      state_ = UnitState::Idle;
    }
  }
}

Worker::Worker() {
  type_ = EntityType::Unit;
  unit_type_ = UnitType::Worker;
  health_ = 50;
  max_health_ = 50;
  speed_ = 1.0f;
  damage_ = 3;
}

void Worker::update(int tick) {
  Unit::update(tick);
  
  if (state_ == UnitState::Working && hasReachedTarget()) {
    clearTarget();
    setState(UnitState::Idle);
  }
}

bool Worker::canCarryMore() const {
  return (carried_food_ + carried_stone_) < carry_capacity_;
}

void Worker::addCarriedFood(int amount) {
  int space = carry_capacity_ - carried_food_ - carried_stone_;
  carried_food_ += (amount < space) ? amount : space;
}

void Worker::addCarriedStone(int amount) {
  int space = carry_capacity_ - carried_food_ - carried_stone_;
  carried_stone_ += (amount < space) ? amount : space;
}

void Worker::clearCarried() {
  carried_food_ = 0;
  carried_stone_ = 0;
}

Warrior::Warrior() {
  type_ = EntityType::Unit;
  unit_type_ = UnitType::Warrior;
  health_ = 100;
  max_health_ = 100;
  speed_ = 1.5f;
  damage_ = 10;
  attack_range_ = 1;
  attack_cooldown_ = 5;
}

bool Warrior::canAttack() const {
  return ticks_since_last_attack_ >= attack_cooldown_;
}

void Warrior::update(int tick) {
  (void)tick;
  Unit::update(tick);
  
  if (state_ == UnitState::Fighting && target_entity_id_ != 0) {
    incrementAttackTimer();
  } else if (state_ != UnitState::Fighting) {
    incrementAttackTimer();
  }
}

}  // namespace strategium
