#include "strategium/world/world.h"
#include <cmath>
#include <climits>
#include <algorithm>
#include "strategium/game/game_state.h"
#include "strategium/world/pathfinding.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include <iostream>

namespace strategium {

namespace {

bool isInteractionRange(int x1, int y1, int x2, int y2) {
  return std::abs(x1 - x2) <= 1 && std::abs(y1 - y2) <= 1;
}

bool isInteractionRangeToBuilding(int x, int y, const Building& building)
{
  const int nearest_x = std::clamp(x, building.getX(), building.getX() + building.getBuildWidth() - 1);
  const int nearest_y = std::clamp(y, building.getY(), building.getY() + building.getBuildHeight() - 1);
  return isInteractionRange(x, y, nearest_x, nearest_y);
}

int distanceSquaredToEntityFootprint(const Entity& from, const Entity& target)
{
  if (const auto* building = dynamic_cast<const Building*>(&target)) {
    const int nearest_x = std::clamp(from.getX(), building->getX(), building->getX() + building->getBuildWidth() - 1);
    const int nearest_y = std::clamp(from.getY(), building->getY(), building->getY() + building->getBuildHeight() - 1);
    return World::getDistanceSquared(from.getX(), from.getY(), nearest_x, nearest_y);
  }

  return World::getDistanceSquared(&from, &target);
}

std::pair<int, int> findAccessiblePerimeterCell(const Map& map, const Building& building, int from_x, int from_y)
{
  const int left = building.getX() - 1;
  const int right = building.getX() + building.getBuildWidth();
  const int top = building.getY() - 1;
  const int bottom = building.getY() + building.getBuildHeight();
  std::pair<int, int> best{-1, -1};
  int best_distance = INT_MAX;

  for (int y = top; y <= bottom; ++y) {
    for (int x = left; x <= right; ++x) {
      const bool on_border = x == left || x == right || y == top || y == bottom;
      if (!on_border || !map.isValidPosition(x, y)) {
        continue;
      }

      const auto& cell = map.getCell(x, y);
      if (cell.isPassable() && !cell.hasObject()) {
        const int distance = World::getDistanceSquared(from_x, from_y, x, y);
        if (distance < best_distance) {
          best_distance = distance;
          best = {x, y};
        }
      }
    }
  }

  return best;
}

}  // namespace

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
  if (entity->getId() == 0) {
    entity->setId(next_entity_id_++);
  } else {
    next_entity_id_ = std::max(next_entity_id_, entity->getId() + 1);
  }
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
  updateUnitMovement();
  updateFogOfWar();
  updateCombat();
  updateDigging();
}

bool World::isCellOccupiedByUnit(int x, int y, uint64_t ignore_id) const {
  for (const auto& entity : entities_) {
    if (!entity || !entity->isAlive() || entity->getId() == ignore_id) {
      continue;
    }
    if (entity->getType() != EntityType::Unit) {
      continue;
    }
    if (entity->getX() == x && entity->getY() == y) {
      return true;
    }
  }
  return false;
}

bool World::isBuildingAreaFree(int x, int y, int width, int height) const {
  for (int dy = 0; dy < height; ++dy) {
    for (int dx = 0; dx < width; ++dx) {
      const int cell_x = x + dx;
      const int cell_y = y + dy;
      if (!map_.isValidPosition(cell_x, cell_y)) {
        return false;
      }
      const auto& cell = map_.getCell(cell_x, cell_y);
      if (!cell.isPassable() || cell.hasObject() || cell.hasResource() ||
          isCellOccupiedByUnit(cell_x, cell_y)) {
        return false;
      }
    }
  }
  return true;
}

std::pair<int, int> World::findNearestFreeCell(int center_x, int center_y, int max_radius, uint64_t ignore_id) const {
  if (map_.isValidPosition(center_x, center_y)) {
    const auto& center_cell = map_.getCell(center_x, center_y);
    if (center_cell.isPassable() && !center_cell.hasObject() &&
        !isCellOccupiedByUnit(center_x, center_y, ignore_id)) {
      return {center_x, center_y};
    }
  }

  for (int radius = 1; radius <= max_radius; ++radius) {
    for (int y = center_y - radius; y <= center_y + radius; ++y) {
      for (int x = center_x - radius; x <= center_x + radius; ++x) {
        const bool on_border =
            x == center_x - radius || x == center_x + radius ||
            y == center_y - radius || y == center_y + radius;
        if (!on_border || !map_.isValidPosition(x, y)) {
          continue;
        }

        const auto& cell = map_.getCell(x, y);
        if (cell.isPassable() && !cell.hasObject() && !isCellOccupiedByUnit(x, y, ignore_id)) {
          return {x, y};
        }
      }
    }
  }

  return {-1, -1};
}

std::pair<int, int> World::findNearestFreeCellAroundBuilding(const Entity& building, int max_radius) const {
  const auto* building_entity = dynamic_cast<const Building*>(&building);
  if (!building_entity) {
    return findNearestFreeCell(building.getX(), building.getY(), max_radius);
  }

  const int center_x = building_entity->getX() + building_entity->getBuildWidth() / 2;
  const int center_y = building_entity->getY() + building_entity->getBuildHeight() / 2;

  for (int radius = 0; radius <= max_radius; ++radius) {
    const int left = building_entity->getX() - 1 - radius;
    const int right = building_entity->getX() + building_entity->getBuildWidth() + radius;
    const int top = building_entity->getY() - 1 - radius;
    const int bottom = building_entity->getY() + building_entity->getBuildHeight() + radius;

    for (int y = top; y <= bottom; ++y) {
      for (int x = left; x <= right; ++x) {
        const bool on_border = x == left || x == right || y == top || y == bottom;
        if (!on_border || !map_.isValidPosition(x, y)) {
          continue;
        }

        const auto& cell = map_.getCell(x, y);
        if (cell.isPassable() && !cell.hasObject() && !isCellOccupiedByUnit(x, y)) {
          return {x, y};
        }
      }
    }
  }

  return {-1, -1};
}

void World::updateUnitMovement() {
  for (const auto& entity : entities_) {
    auto* unit = dynamic_cast<Unit*>(entity.get());
    if (!unit || !unit->isAlive() || unit->getState() != UnitState::Moving) {
      continue;
    }

    const auto& path = unit->getPath();
    if (!path.empty()) {
      const auto& next = path.front();
      if (map_.isValidPosition(next.first, next.second) &&
          map_.getCell(next.first, next.second).isPassable() &&
          !map_.getCell(next.first, next.second).hasObject() &&
          !isCellOccupiedByUnit(next.first, next.second, unit->getId())) {
        unit->moveToNextPathCell();
      } else {
        bool sidestepped = false;
        std::pair<int, int> best_step{-1, -1};
        int best_distance = INT_MAX;
        for (const auto& dir : std::vector<std::pair<int, int>>{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}) {
          const int candidate_x = unit->getX() + dir.first;
          const int candidate_y = unit->getY() + dir.second;
          if (!map_.isValidPosition(candidate_x, candidate_y)) {
            continue;
          }
          const auto& candidate_cell = map_.getCell(candidate_x, candidate_y);
          if (!candidate_cell.isPassable() || candidate_cell.hasObject() ||
              isCellOccupiedByUnit(candidate_x, candidate_y, unit->getId())) {
            continue;
          }
          const int distance = getDistanceSquared(candidate_x, candidate_y,
                                                  unit->getTargetX(), unit->getTargetY());
          if (distance < best_distance) {
            best_distance = distance;
            best_step = {candidate_x, candidate_y};
          }
        }

        if (best_step.first >= 0) {
          unit->setPosition(best_step.first, best_step.second);
          sidestepped = true;
        }

        int reroute_x = unit->getTargetX();
        int reroute_y = unit->getTargetY();

        if (map_.isValidPosition(reroute_x, reroute_y)) {
          const auto& target_cell = map_.getCell(reroute_x, reroute_y);
          if (target_cell.hasResource() || target_cell.getType() == CellType::Wall) {
            std::vector<std::pair<int, int>> candidates;
            for (const auto& dir : std::vector<std::pair<int, int>>{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}) {
              const int adj_x = reroute_x + dir.first;
              const int adj_y = reroute_y + dir.second;
              if (!map_.isValidPosition(adj_x, adj_y)) {
                continue;
              }
              const auto& adj_cell = map_.getCell(adj_x, adj_y);
              if (!adj_cell.isPassable() || adj_cell.hasObject() ||
                  isCellOccupiedByUnit(adj_x, adj_y, unit->getId())) {
                continue;
              }
              candidates.push_back({adj_x, adj_y});
            }

            if (!candidates.empty()) {
              auto best = candidates.front();
              int best_distance = getDistanceSquared(unit->getX(), unit->getY(), best.first, best.second);
              for (const auto& candidate : candidates) {
                const int distance = getDistanceSquared(unit->getX(), unit->getY(),
                                                        candidate.first, candidate.second);
                if (distance < best_distance) {
                  best_distance = distance;
                  best = candidate;
                }
              }
              reroute_x = best.first;
              reroute_y = best.second;
            }
          } else if (!target_cell.isPassable() || target_cell.hasObject() ||
                     isCellOccupiedByUnit(reroute_x, reroute_y, unit->getId())) {
            auto [free_x, free_y] = findNearestFreeCell(reroute_x, reroute_y, 6, unit->getId());
            if (free_x >= 0 && free_y >= 0) {
              reroute_x = free_x;
              reroute_y = free_y;
            }
          }
        } else {
          auto [free_x, free_y] = findNearestFreeCell(reroute_x, reroute_y, 6, unit->getId());
          if (free_x >= 0 && free_y >= 0) {
            reroute_x = free_x;
            reroute_y = free_y;
          }
        }

        Pathfinding pathfinding;
        auto reroute_path = pathfinding.findPath(getMap(),
                                                 unit->getX(), unit->getY(),
                                                 reroute_x, reroute_y,
                                                 true);
        if (!reroute_path.empty()) {
          unit->setPath(reroute_path);
        } else if (!sidestepped) {
          unit->clearPath();
          if (unit->getTargetEntityId() == 0) {
            unit->setState(UnitState::Idle);
            unit->clearTarget();
          }
        }
      }
    }

    if (unit->getPath().empty() && unit->getTargetEntityId() == 0) {
      if (unit->hasReachedTarget()) {
        bool should_idle = true;
        if (map_.isValidPosition(unit->getTargetX(), unit->getTargetY())) {
          const auto& target_cell = map_.getCell(unit->getTargetX(), unit->getTargetY());
          if (target_cell.hasResource() || target_cell.getType() == CellType::Wall) {
            should_idle = false;
          }
        }
        if (should_idle) {
          unit->setState(UnitState::Idle);
        }
      } else if (map_.isValidPosition(unit->getTargetX(), unit->getTargetY()) &&
                 map_.getCell(unit->getTargetX(), unit->getTargetY()).isPassable() &&
                 !map_.getCell(unit->getTargetX(), unit->getTargetY()).hasResource()) {
        unit->setState(UnitState::Idle);
      }
    }
  }
}

void World::updateDigging() {
  for (const auto& entity : entities_) {
    auto* worker = dynamic_cast<Worker*>(entity.get());
    if (!worker || !worker->isAlive()) {
      continue;
    }

    if (worker->getState() == UnitState::Moving &&
        worker->getTargetX() >= 0 && worker->getTargetY() >= 0 &&
        isInteractionRange(worker->getX(), worker->getY(), worker->getTargetX(), worker->getTargetY()) &&
        getMap().isValidPosition(worker->getTargetX(), worker->getTargetY()) &&
        getMap().getCell(worker->getTargetX(), worker->getTargetY()).getType() == CellType::Wall) {
      worker->setState(UnitState::Working);
    }

    if (worker->getState() == UnitState::Working &&
        worker->getTargetX() >= 0 && worker->getTargetY() >= 0 &&
        isInteractionRange(worker->getX(), worker->getY(), worker->getTargetX(), worker->getTargetY())) {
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
        std::cout << "[world] worker " << worker->getId() << " digs wall at "
                  << target_x << "," << target_y << " remaining="
                  << cell.getDurability() << "\n";
        
        if (cell.getDurability() <= 0) {
          cell.setType(CellType::Surface);
          cell.setPassable(true);
          cell.setDurability(0);
          cell.clearObject();
          worker->setState(UnitState::Idle);
          worker->clearTarget();
          worker->clearPath();
        } else {
          worker->setState(UnitState::Working);
        }
      } else {
        worker->setState(UnitState::Idle);
        worker->clearTarget();
        worker->clearPath();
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

    if (worker->getState() == UnitState::Moving &&
        worker->getTargetX() >= 0 && worker->getTargetY() >= 0 &&
        isInteractionRange(worker->getX(), worker->getY(), worker->getTargetX(), worker->getTargetY()) &&
        getMap().isValidPosition(worker->getTargetX(), worker->getTargetY()) &&
        getMap().getCell(worker->getTargetX(), worker->getTargetY()).hasResource()) {
      worker->setState(UnitState::Working);
    }

    if (worker->getState() == UnitState::Working &&
        worker->getTargetX() >= 0 && worker->getTargetY() >= 0 &&
        isInteractionRange(worker->getX(), worker->getY(), worker->getTargetX(), worker->getTargetY())) {
      int target_x = worker->getTargetX();
      int target_y = worker->getTargetY();

      if (!getMap().isValidPosition(target_x, target_y)) {
        worker->setState(UnitState::Idle);
        worker->clearTarget();
        continue;
      }

      auto& cell = getMap().getCell(target_x, target_y);

      if (cell.hasResource()) {
        if (worker->canCarryMore()) {
          auto* resource_node = cell.getResourceNode();
          if (resource_node && resource_node->amount > 0) {
            const int carried_total = worker->getCarriedFood() + worker->getCarriedStone();
            int available_space = worker->getCarryCapacity() - carried_total;
            int amount = (resource_node->amount < available_space) ? resource_node->amount : available_space;
            if (resource_node->type == ResourceType::Stone) {
              worker->addCarriedStone(amount);
            } else if (resource_node->type == ResourceType::Food) {
              worker->addCarriedFood(amount);
            }
            resource_node->amount -= amount;
            std::cout << "[world] worker " << worker->getId() << " gathered "
                      << amount << " of "
                      << (resource_node->type == ResourceType::Food ? "food" : "stone")
                      << " at " << target_x << "," << target_y
                      << " remaining=" << resource_node->amount << "\n";

            if (!cell.hasResource()) {
              cell.clearResourceNode();
            }
          }
        }

        if (!worker->canCarryMore() || !cell.hasResource()) {
          auto* main_hall = findNearestMainHall(worker->getOwnerId(), worker->getX(), worker->getY());
          if (main_hall) {
            const auto* hall_building = dynamic_cast<const Building*>(main_hall);
            const auto [deposit_x, deposit_y] =
                hall_building ? findAccessiblePerimeterCell(getMap(), *hall_building, worker->getX(), worker->getY())
                              : std::pair<int, int>{-1, -1};
            if (deposit_x < 0 || deposit_y < 0) {
              worker->setState(UnitState::Idle);
              worker->clearTarget();
              worker->clearPath();
              continue;
            }

            worker->setTarget(deposit_x, deposit_y);
            worker->setState(UnitState::Moving);

            Pathfinding pathfinding;
            auto path = pathfinding.findPath(getMap(), worker->getX(), worker->getY(),
                                            deposit_x, deposit_y, true);
            worker->setPath(path);
          } else {
            worker->setState(UnitState::Idle);
            worker->clearTarget();
            worker->clearPath();
          }
        }
      }
    } else if (worker->getCarriedStone() > 0 || worker->getCarriedFood() > 0) {
      auto* main_hall = dynamic_cast<MainHall*>(findNearestMainHall(worker->getOwnerId(), worker->getX(), worker->getY()));
      if (main_hall && isInteractionRangeToBuilding(worker->getX(), worker->getY(), *main_hall)) {
        Player* player = game_state.getPlayer(worker->getOwnerId());
        if (player) {
          int food = worker->getCarriedFood();
          int stone = worker->getCarriedStone();
          if (food > 0 || stone > 0) {
            player->getResources().add(food, stone);
            std::cout << "[world] worker " << worker->getId() << " delivered food="
                      << food << " stone=" << stone << " to player "
                      << worker->getOwnerId() << "\n";
            worker->clearCarried();
          }
        }

        const int resource_x = worker->getResourceTargetX();
        const int resource_y = worker->getResourceTargetY();
        if (getMap().isValidPosition(resource_x, resource_y)) {
          const auto& resource_cell = getMap().getCell(resource_x, resource_y);
          if (resource_cell.hasResource()) {
            Pathfinding pathfinding;
            auto path = pathfinding.findPath(getMap(),
                                             worker->getX(), worker->getY(),
                                             resource_x, resource_y,
                                             true);

            if (path.empty()) {
              for (const auto& dir : std::vector<std::pair<int, int>>{{0, -1}, {1, 0}, {0, 1}, {-1, 0}}) {
                const int adj_x = resource_x + dir.first;
                const int adj_y = resource_y + dir.second;
                if (!getMap().isValidPosition(adj_x, adj_y)) {
                  continue;
                }
                const auto& adj_cell = getMap().getCell(adj_x, adj_y);
                if (!adj_cell.isPassable() || adj_cell.hasObject() || isCellOccupiedByUnit(adj_x, adj_y, worker->getId())) {
                  continue;
                }
                path = pathfinding.findPath(getMap(),
                                            worker->getX(), worker->getY(),
                                            adj_x, adj_y,
                                            true);
                if (!path.empty()) {
                  break;
                }
              }
            }

            if (!path.empty()) {
              worker->setTarget(resource_x, resource_y);
              worker->setPath(path);
              worker->setState(UnitState::Moving);
              continue;
            }
          }
        }

        worker->setState(UnitState::Idle);
        worker->clearTarget();
        worker->clearPath();
        worker->clearResourceTarget();
      } else if (main_hall) {
        const auto [deposit_x, deposit_y] =
            findAccessiblePerimeterCell(getMap(), *main_hall, worker->getX(), worker->getY());
        if (deposit_x >= 0 && deposit_y >= 0) {
          Pathfinding pathfinding;
          auto path = pathfinding.findPath(getMap(),
                                           worker->getX(), worker->getY(),
                                           deposit_x, deposit_y,
                                           true);
          if (!path.empty() || (worker->getX() == deposit_x && worker->getY() == deposit_y)) {
            worker->setTarget(deposit_x, deposit_y);
            worker->setPath(path);
            worker->setState(UnitState::Moving);
          }
        }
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

    if (warrior->getState() == UnitState::Moving && warrior->getTargetEntityId() != 0) {
      auto* target = getEntity(warrior->getTargetEntityId());
      if (target && target->isAlive()) {
        const int range = warrior->getAttackRange();
        const int dist_sq = distanceSquaredToEntityFootprint(*warrior, *target);
        if (dist_sq <= range * range) {
          warrior->setState(UnitState::Fighting);
        }
      } else {
        warrior->setState(UnitState::Idle);
        warrior->clearTarget();
        warrior->clearPath();
      }
    }

    if (warrior->getState() == UnitState::Fighting && warrior->getTargetEntityId() != 0) {
      auto* target = getEntity(warrior->getTargetEntityId());
      if (target && target->isAlive()) {
        int range = warrior->getAttackRange();
        int dist_sq = distanceSquaredToEntityFootprint(*warrior, *target);
        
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
        warrior->clearPath();
      }
    } else if (warrior->getState() == UnitState::Idle) {
      auto* nearest_enemy = findNearestEnemy(warrior);
      if (nearest_enemy) {
        int range = warrior->getAttackRange();
        int dist_sq = distanceSquaredToEntityFootprint(*warrior, *nearest_enemy);
        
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
