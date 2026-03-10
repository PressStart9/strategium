#pragma once

#include <unordered_map>
#include <optional>
#include "strategium/core/types.h"

namespace strategium {

class Cell {
public:
  Cell() = default;

  CellType getType() const { return type_; }
  bool isPassable() const { return passable_; }
  int getDurability() const { return durability_; }
  uint64_t getObjectId() const { return object_id_; }
  FogVisibility getVisibility(int player_id) const;
  bool isVisible(int player_id) const;
  bool isExplored(int player_id) const;
  const ResourceNode* getResourceNode() const { return resource_node_ ? &(*resource_node_) : nullptr; }
  ResourceNode* getResourceNode() { return resource_node_ ? &(*resource_node_) : nullptr; }

  void setType(CellType type) { type_ = type; }
  void setPassable(bool passable) { passable_ = passable; }
  void setDurability(int durability) { durability_ = durability; }
  void setObjectId(uint64_t id) { object_id_ = id; }
  void setVisibility(int player_id, FogVisibility visibility);
  void setResourceNode(const ResourceNode& node) { resource_node_ = node; }
  void clearResourceNode() { resource_node_.reset(); }

  bool hasObject() const { return object_id_ != 0; }
  void clearObject() { object_id_ = 0; }
  bool hasResource() const { return resource_node_ && !resource_node_->isDepleted(); }

private:
  CellType type_ = CellType::Surface;
  bool passable_ = true;
  int durability_ = 0;
  uint64_t object_id_ = 0;
  std::unordered_map<int, FogVisibility> visibility_map_;
  std::optional<ResourceNode> resource_node_;
};

}  // namespace strategium
