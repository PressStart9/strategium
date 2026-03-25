#include "strategium/world/world.h"
#include <cmath>
#include <climits>
#include <algorithm>
#include "strategium/game/game_state.h"
#include "strategium/world/pathfinding.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"

namespace strategium {

void World::initialize(int width, int height) {
  map_.generate(width, height, true);
}

void World::updateFogOfWar() {
  std::vector<int> player_ids;
  for (const auto& entity : entities_) {
    int owner_id = entity->getOwnerId();
    if (owner_id >= 0) {
      bool found = false;
      for (int pid : player_ids) {
        if (pid == owner_id) {
          found = true;
          break;
        }
      }
      if (!found) {
        player_ids.push_back(owner_id);
      }
    }
  }

  for (int player_id : player_ids) {
    for (int y = 0; y < map_.getHeight(); ++y) {
      for (int x = 0; x < map_.getWidth(); ++x) {
        auto& cell = map_.getCell(x, y);
        if (cell.getVisibility(player_id) == FogVisibility::Visible) {
          cell.setVisibility(player_id, FogVisibility::Explored);
        }
        cell.setVisibility(player_id, FogVisibility::Hidden);
      }
    }
  }

  for (const auto& entity : entities_) {
    if (entity->getOwnerId() >= 0) {
      revealFogAroundEntity(entity.get(), kFogRadius);
    }
  }
}

void World::revealFogAroundEntity(const Entity* entity, int radius) {
  int owner_id = entity->getOwnerId();
  int center_x = entity->getX();
  int center_y = entity->getY();

  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      int x = center_x + dx;
      int y = center_y + dy;

      if (!map_.isValidPosition(x, y)) {
        continue;
      }

      int distance_sq = dx * dx + dy * dy;
      if (distance_sq <= radius * radius) {
        auto& cell = map_.getCell(x, y);
        if (cell.getVisibility(owner_id) == FogVisibility::Hidden) {
          cell.setVisibility(owner_id, FogVisibility::Visible);
        } else if (cell.getVisibility(owner_id) == FogVisibility::Explored) {
          cell.setVisibility(owner_id, FogVisibility::Visible);
        }
      }
    }
  }
}

void World::loadMap(const std::string& filename) {
  map_.loadFromFile(filename);
}

void World::addEntity(std::shared_ptr<Entity> entity) {
  entity->setId(next_entity_id_++);
  entities_.push_back(entity);
  entity_index_[entity->getId()] = entities_.size() - 1;
}

void World::removeEntity(uint64_t id) {
  auto it = entity_index_.find(id);
  if (it != entity_index_.end()) {
    size_t index = it->second;
    entities_[index] = entities_.back();
    entity_index_[entities_[index]->getId()] = index;
    entities_.pop_back();
    entity_index_.erase(it);
  }
}

Entity* World::getEntity(uint64_t id) {
  auto it = entity_index_.find(id);
  if (it != entity_index_.end()) {
    return entities_[it->second].get();
  }
  return nullptr;
}

const Entity* World::getEntity(uint64_t id) const {
  auto it = entity_index_.find(id);
  if (it != entity_index_.end()) {
    return entities_[it->second].get();
  }
  return nullptr;
}

std::vector<std::shared_ptr<Entity>>& World::getEntities() {
  return entities_;
}

const std::vector<std::shared_ptr<Entity>>& World::getEntities() const {
  return entities_;
}

void World::update(int tick) {
  for (auto& entity : entities_) {
    entity->update(tick);
  }
  updateFogOfWar();
  updateCombat();
  updateDigging();
}

void World::updateDigging() {
  for (const auto& entity : entities_) {
    auto* worker = dynamic_cast<Worker*>(entity.get());
    if (!worker || !worker->isAlive()) {
      continue;
    }

    if (worker->getState() == UnitState::Working && worker->hasReachedTarget()) {
      int target_x = worker->getTargetX();
      int target_y = worker->getTargetY();
      
      if (!getMap().isValidPosition(target_x, target_y)) {
        worker->setState(UnitState::Idle);
        worker->clearTarget();
        continue;
      }

      auto& cell = getMap().getCell(target_x, target_y);
      
      if (cell.getType() == CellType::Wall && cell.getDurability() > 0) {
        int damage = worker->getDamage();
        cell.setDurability(cell.getDurability() - damage);
        
        if (cell.getDurability() <= 0) {
          cell.setType(CellType::Surface);
          cell.setPassable(true);
          cell.setDurability(0);
          cell.clearObject();
        }
        
        worker->setState(UnitState::Idle);
        worker->clearTarget();
      } else {
        worker->setState(UnitState::Idle);
        worker->clearTarget();
      }
    }
  }
}

void World::updateResources(GameState& game_state) {
  for (auto& entity : entities_) {
    auto* worker = dynamic_cast<Worker*>(entity.get());
    if (!worker || !worker->isAlive()) {
      continue;
    }

    if (worker->getState() == UnitState::Working && worker->hasReachedTarget()) {
      int target_x = worker->getTargetX();
      int target_y = worker->getTargetY();

      if (!getMap().isValidPosition(target_x, target_y)) {
        worker->setState(UnitState::Idle);
        worker->clearTarget();
        continue;
      }

      auto& cell = getMap().getCell(target_x, target_y);

      if (cell.getType() == CellType::Stone && cell.hasResource()) {
        if (worker->canCarryMore()) {
          auto* resource_node = cell.getResourceNode();
          if (resource_node && resource_node->amount > 0) {
            int available_space = worker->getCarryCapacity() - worker->getCarriedStone();
            int amount = (resource_node->amount < available_space) ? resource_node->amount : available_space;
            worker->addCarriedStone(amount);
            resource_node->amount -= amount;

            if (!cell.hasResource()) {
              cell.clearResourceNode();
            }
          }
        }

        if (!worker->canCarryMore() || !cell.hasResource()) {
          auto* main_hall = findNearestMainHall(worker->getOwnerId(), worker->getX(), worker->getY());
          if (main_hall) {
            worker->setTarget(main_hall->getX(), main_hall->getY());
            worker->setState(UnitState::Moving);

            Pathfinding pathfinding;
            auto path = pathfinding.findPath(getMap(), worker->getX(), worker->getY(),
                                            main_hall->getX(), main_hall->getY(), true);
            worker->setPath(path);
          } else {
            worker->setState(UnitState::Idle);
            worker->clearTarget();
          }
        }
      }
    } else if (worker->getState() == UnitState::Moving && worker->hasReachedTarget()) {
      auto* main_hall = dynamic_cast<MainHall*>(findNearestMainHall(worker->getOwnerId(), worker->getX(), worker->getY()));
      if (main_hall && worker->getX() == main_hall->getX() && worker->getY() == main_hall->getY()) {
        Player* player = game_state.getPlayer(worker->getOwnerId());
        if (player) {
          int stone = worker->getCarriedStone();
          if (stone > 0) {
            player->getResources().add(0, stone);
            worker->clearCarried();
          }
        }
        worker->setState(UnitState::Idle);
      }
    }
  }
}

Entity* World::findNearestMainHall(int owner_id, int from_x, int from_y) {
  Entity* nearest = nullptr;
  int min_dist_sq = INT32_MAX;

  for (auto& entity : entities_) {
    if (!entity->isAlive()) continue;
    if (entity->getOwnerId() != owner_id) continue;

    auto* main_hall = dynamic_cast<MainHall*>(entity.get());
    if (!main_hall) continue;

    int dist_sq = getDistanceSquared(from_x, from_y, entity->getX(), entity->getY());
    if (dist_sq < min_dist_sq) {
      min_dist_sq = dist_sq;
      nearest = entity.get();
    }
  }

  return nearest;
}

int World::getDistanceSquared(const Entity* a, const Entity* b) {
  if (!a || !b) return INT32_MAX;
  return getDistanceSquared(a->getX(), a->getY(), b->getX(), b->getY());
}

int World::getDistanceSquared(int x1, int y1, int x2, int y2) {
  int dx = x2 - x1;
  int dy = y2 - y1;
  return dx * dx + dy * dy;
}

void World::updateCombat() {
  for (const auto& entity : entities_) {
    auto* warrior = dynamic_cast<Warrior*>(entity.get());
    if (!warrior || !warrior->isAlive()) {
      continue;
    }

    if (warrior->getState() == UnitState::Fighting && warrior->getTargetEntityId() != 0) {
      auto* target = getEntity(warrior->getTargetEntityId());
      if (target && target->isAlive()) {
        int range = warrior->getAttackRange();
        int dist_sq = getDistanceSquared(warrior, target);
        
        if (dist_sq <= range * range) {
          if (warrior->canAttack()) {
            target->takeDamage(warrior->getDamage());
            warrior->resetAttackTimer();
            
            if (!target->isAlive()) {
              warrior->setState(UnitState::Idle);
              warrior->clearTarget();
            }
          }
        } else {
          warrior->setState(UnitState::Moving);
        }
      } else {
        warrior->setState(UnitState::Idle);
        warrior->clearTarget();
      }
    } else if (warrior->getState() == UnitState::Idle) {
      auto* nearest_enemy = findNearestEnemy(warrior);
      if (nearest_enemy) {
        int range = warrior->getAttackRange();
        int dist_sq = getDistanceSquared(warrior, nearest_enemy);
        
        if (dist_sq <= range * range && warrior->canAttack()) {
          warrior->setTargetEntityId(nearest_enemy->getId());
          warrior->setState(UnitState::Fighting);
          nearest_enemy->takeDamage(warrior->getDamage());
          warrior->resetAttackTimer();
        }
      }
    }
  }

  removeDeadEntities();
}

Entity* World::findNearestEnemy(const Entity* entity) {
  if (!entity) return nullptr;

  int owner_id = entity->getOwnerId();
  Entity* nearest = nullptr;
  int min_dist_sq = INT32_MAX;

  for (auto& other : entities_) {
    if (!other->isAlive()) continue;
    if (other->getOwnerId() == owner_id) continue;
    if (other->getOwnerId() < 0) continue;

    int dist_sq = getDistanceSquared(entity, other.get());
    if (dist_sq < min_dist_sq) {
      min_dist_sq = dist_sq;
      nearest = other.get();
    }
  }

  return nearest;
}

void World::removeDeadEntities() {
  std::vector<uint64_t> dead_ids;
  for (const auto& entity : entities_) {
    if (!entity->isAlive()) {
      dead_ids.push_back(entity->getId());
    }
  }

  for (uint64_t id : dead_ids) {
    removeEntity(id);
  }
}

}  // namespace strategium
