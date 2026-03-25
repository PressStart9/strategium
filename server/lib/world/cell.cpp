#include "strategium/world/cell.h"

namespace strategium {

FogVisibility Cell::getVisibility(int player_id) const {
  auto it = visibility_map_.find(player_id);
  if (it != visibility_map_.end()) {
    return it->second;
  }
  return FogVisibility::Hidden;
}

bool Cell::isVisible(int player_id) const {
  return getVisibility(player_id) == FogVisibility::Visible;
}

bool Cell::isExplored(int player_id) const {
  auto vis = getVisibility(player_id);
  return vis == FogVisibility::Visible || vis == FogVisibility::Explored;
}

void Cell::setVisibility(int player_id, FogVisibility visibility) {
  visibility_map_[player_id] = visibility;
}

}  // namespace strategium
