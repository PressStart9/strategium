#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include "strategium/core/types.h"

namespace strategium {

struct Resources {
  int food = 0;
  int stone = 0;

  bool canAfford(int food_cost, int stone_cost) const {
    return food >= food_cost && stone >= stone_cost;
  }

  void spend(int food_cost, int stone_cost) {
    food -= food_cost;
    stone -= stone_cost;
  }

  void add(int food_amount, int stone_amount) {
    food += food_amount;
    stone += stone_amount;
  }
};

class Player {
public:
  Player() = default;
  Player(int id, const std::string& name, int color);

  int getId() const { return id_; }
  const std::string& getName() const { return name_; }
  int getColor() const { return color_; }
  PlayerStatus getStatus() const { return status_; }
  const std::vector<uint64_t>& getEntityIds() const { return entity_ids_; }

  void setStatus(PlayerStatus status) { status_ = status; }
  void setResources(const Resources& res) { resources_ = res; }
  void addEntityId(uint64_t id) { entity_ids_.push_back(id); }
  void removeEntityId(uint64_t id);

  bool isAlive() const { return status_ == PlayerStatus::Active; }

  Resources& getResources() { return resources_; }
  const Resources& getResources() const { return resources_; }

  bool spendResources(int food_cost, int stone_cost) {
    if (resources_.canAfford(food_cost, stone_cost)) {
      resources_.spend(food_cost, stone_cost);
      return true;
    }
    return false;
  }

private:
  int id_ = -1;
  std::string name_;
  int color_ = 0;
  PlayerStatus status_ = PlayerStatus::Active;
  Resources resources_;
  std::vector<uint64_t> entity_ids_;
};

}  // namespace strategium
