#pragma once

#include <cstdint>

namespace strategium {

enum class EntityType {
  None = 0,
  Unit,
  Building
};

enum class UnitType {
  None = 0,
  Worker,
  Warrior
};

enum class BuildingType {
  None = 0,
  MainHall,
  Wall,
  Storage,
  Barracks
};

enum class CellType {
  Surface = 0,
  Wall,
  Stone,
  Water,
  Building
};

enum class CommandTag {
  None = 0,
  Move,
  Attack,
  Build,
  Dig,
  Gather,
  Produce,
  Cancel
};

enum class PlayerStatus {
  Active = 0,
  Defeated,
  Disconnected
};

enum class UnitState {
  Idle = 0,
  Moving,
  Working,
  Fighting,
  Dead
};

enum class FogVisibility {
  Hidden = 0,
  Explored,
  Visible
};

enum class ResourceType {
  None = 0,
  Food,
  Stone
};

struct ResourceNode {
  ResourceType type = ResourceType::None;
  int amount = 0;
  int max_amount = 100;
  bool isDepleted() const { return amount <= 0; }
};

}  // namespace strategium
