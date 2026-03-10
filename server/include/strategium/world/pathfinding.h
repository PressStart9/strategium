#pragma once

#include <vector>
#include <queue>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include "strategium/world/map.h"

namespace strategium {

struct PathNode {
  int x, y;
  float g_cost;
  float h_cost;
  int parent_x;
  int parent_y;

  float f_cost() const { return g_cost + h_cost; }

  bool operator>(const PathNode& other) const {
    return f_cost() > other.f_cost();
  }
};

class Pathfinding {
public:
  Pathfinding() = default;

  std::vector<std::pair<int, int>> findPath(
      const Map& map,
      int start_x, int start_y,
      int end_x, int end_y,
      bool consider_entities = true);

  static float heuristic(int x1, int y1, int x2, int y2);

private:
  bool isWalkable(const Map& map, int x, int y, bool consider_entities) const;
  std::vector<std::pair<int, int>> getNeighbors(int x, int y) const;
  std::vector<std::pair<int, int>> reconstructPath(
      const std::unordered_map<int, std::pair<int, int>>& came_from,
      int start_x, int start_y,
      int end_x, int end_y,
      int map_width) const;
};

}  // namespace strategium
