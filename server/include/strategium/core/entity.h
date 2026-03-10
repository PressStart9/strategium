#pragma once

#include <cstdint>
#include <algorithm>
#include "strategium/core/types.h"

namespace strategium {

class Entity {
public:
  Entity() = default;
  virtual ~Entity() = default;

  uint64_t getId() const { return id_; }
  EntityType getType() const { return type_; }
  int getOwnerId() const { return owner_id_; }
  int getX() const { return x_; }
  int getY() const { return y_; }
  int getHealth() const { return health_; }
  int getMaxHealth() const { return max_health_; }

  void setId(uint64_t id) { id_ = id; }
  void setOwnerId(int id) { owner_id_ = id; }
  void setPosition(int x, int y) { x_ = x; y_ = y; }
  void setHealth(int health) { health_ = health; }

  virtual void takeDamage(int damage) {
    health_ = std::max(0, health_ - damage);
  }

  bool isAlive() const { return health_ > 0; }

  virtual void update(int tick) = 0;

protected:
  uint64_t id_ = 0;
  EntityType type_ = EntityType::None;
  int owner_id_ = -1;
  int x_ = 0;
  int y_ = 0;
  int health_ = 100;
  int max_health_ = 100;
};

}  // namespace strategium
