#pragma once

#include <memory>
#include <unordered_map>
#include <vector>
#include "strategium/core/entity.h"
#include "strategium/world/map.h"

namespace strategium {

class GameState;

class World {
public:
  static constexpr int kFogRadius = 5;

  World() = default;

  void initialize(int width, int height);
  void loadMap(const std::string& filename);

  Map& getMap() { return map_; }
  const Map& getMap() const { return map_; }

  void addEntity(std::shared_ptr<Entity> entity);
  void removeEntity(uint64_t id);
  Entity* getEntity(uint64_t id);
  const Entity* getEntity(uint64_t id) const;

  std::vector<std::shared_ptr<Entity>>& getEntities();
  const std::vector<std::shared_ptr<Entity>>& getEntities() const;

  void update(int tick);
  void updateFogOfWar();
  void updateCombat();
  void updateResources(GameState& game_state);
  void updateDigging();
  bool isCellOccupiedByUnit(int x, int y, uint64_t ignore_id = 0) const;
  bool isBuildingAreaFree(int x, int y, int width, int height) const;
  std::pair<int, int> findNearestFreeCell(int center_x, int center_y, int max_radius = 8, uint64_t ignore_id = 0) const;
  std::pair<int, int> findNearestFreeCellAroundBuilding(const Entity& building, int max_radius = 6) const;

  static int getDistanceSquared(const Entity* a, const Entity* b);
  static int getDistanceSquared(int x1, int y1, int x2, int y2);

private:
  void revealFogAroundEntity(const Entity* entity, int radius);
  Entity* findNearestEnemy(const Entity* entity);
  Entity* findNearestMainHall(int owner_id, int from_x, int from_y);
  void removeDeadEntities();
  void updateUnitMovement();

  Map map_;
  std::vector<std::shared_ptr<Entity>> entities_;
  std::unordered_map<uint64_t, size_t> entity_index_;
  uint64_t next_entity_id_ = 1;
};

}  // namespace strategium
