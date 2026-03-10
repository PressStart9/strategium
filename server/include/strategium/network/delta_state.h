#pragma once

#include <vector>
#include <unordered_map>
#include <cstdint>
#include <memory>
#include "strategium/core/types.h"

namespace strategium {

enum class EntityDeltaType {
  Added,
  Modified,
  Removed
};

struct CellDelta {
  int x = 0;
  int y = 0;
  int type = 0;
  bool passable = true;
  int durability = 0;
  bool has_resource = false;
  int resource_type = 0;
  int resource_amount = 0;
  bool visible = true;
};

struct EntityDelta {
  uint64_t id = 0;
  EntityDeltaType delta_type = EntityDeltaType::Modified;

  int entity_type = 0;
  int owner_id = -1;
  int x = 0;
  int y = 0;
  int health = 0;
  int max_health = 0;

  int unit_type = 0;
  int unit_state = 0;
  float speed = 0.0f;
  int current_command_id = -1;

  int building_type = 0;
  int width = 1;
  int height = 1;
  bool complete = false;

  bool position_changed = false;
  bool health_changed = false;
  bool state_changed = false;
  bool owner_changed = false;
};

struct PlayerDelta {
  int id = -1;
  int status = 0;
  int food = 0;
  int stone = 0;
  bool resources_changed = false;
  bool status_changed = false;
  std::vector<uint64_t> added_entity_ids;
  std::vector<uint64_t> removed_entity_ids;
};

struct FogDelta {
  int x = 0;
  int y = 0;
  int visibility = 0;
};

class DeltaState {
public:
  DeltaState() = default;

  int getTick() const { return tick_; }
  void setTick(int tick) { tick_ = tick; }

  const std::vector<EntityDelta>& getEntityDeltas() const { return entity_deltas_; }
  void addEntityDelta(const EntityDelta& delta) { entity_deltas_.push_back(delta); }

  const std::vector<PlayerDelta>& getPlayerDeltas() const { return player_deltas_; }
  void addPlayerDelta(const PlayerDelta& delta) { player_deltas_.push_back(delta); }

  const std::vector<CellDelta>& getCellDeltas() const { return cell_deltas_; }
  void addCellDelta(const CellDelta& delta) { cell_deltas_.push_back(delta); }

  const std::vector<FogDelta>& getFogDeltas() const { return fog_deltas_; }
  void addFogDelta(const FogDelta& delta) { fog_deltas_.push_back(delta); }

  bool is_full_snapshot = false;
  int tick_ = 0;

  int entities_added = 0;
  int entities_modified = 0;
  int entities_removed = 0;
  int players_modified = 0;
  int cells_changed = 0;
  int fog_changes = 0;

  void clear() {
    entity_deltas_.clear();
    player_deltas_.clear();
    cell_deltas_.clear();
    fog_deltas_.clear();
    entities_added = 0;
    entities_modified = 0;
    entities_removed = 0;
    players_modified = 0;
    cells_changed = 0;
    fog_changes = 0;
    is_full_snapshot = false;
    tick_ = 0;
  }

  bool isEmpty() const {
    return entity_deltas_.empty() &&
           player_deltas_.empty() &&
           cell_deltas_.empty() &&
           fog_deltas_.empty();
  }

private:
  std::vector<EntityDelta> entity_deltas_;
  std::vector<PlayerDelta> player_deltas_;
  std::vector<CellDelta> cell_deltas_;
  std::vector<FogDelta> fog_deltas_;
};

class ClientStateCache {
public:
  ClientStateCache() = default;

  bool hasEntity(uint64_t id) const;
  void addEntity(uint64_t id);
  void removeEntity(uint64_t id);
  void updateEntity(uint64_t id);

  int getLastKnownTick() const { return last_known_tick_; }
  void setLastKnownTick(int tick) { last_known_tick_ = tick; }

  void clear();

  size_t getEntityCount() const { return known_entities_.size(); }

private:
  std::unordered_map<uint64_t, bool> known_entities_;
  int last_known_tick_ = 0;
};

}  // namespace strategium
