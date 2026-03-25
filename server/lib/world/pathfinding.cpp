#include "strategium/world/pathfinding.h"

namespace strategium {

std::vector<std::pair<int, int>> Pathfinding::findPath(
    const Map& map,
    int start_x, int start_y,
    int end_x, int end_y,
    bool consider_entities) {

  if (!map.isValidPosition(start_x, start_y) ||
      !map.isValidPosition(end_x, end_y)) {
    return {};
  }

  if (!isWalkable(map, end_x, end_y, consider_entities)) {
    return {};
  }

  if (start_x == end_x && start_y == end_y) {
    return {};
  }

  std::priority_queue<PathNode, std::vector<PathNode>, std::greater<PathNode>> open_set;
  std::unordered_map<int, std::pair<int, int>> came_from;
  std::unordered_map<int, float> g_score;

  int map_width = map.getWidth();
  auto hash = [map_width](int x, int y) {
    return y * map_width + x;
  };

  PathNode start_node{start_x, start_y, 0, heuristic(start_x, start_y, end_x, end_y), -1, -1};
  open_set.push(start_node);
  g_score[hash(start_x, start_y)] = 0;

  while (!open_set.empty()) {
    PathNode current = open_set.top();
    open_set.pop();

    if (current.x == end_x && current.y == end_y) {
      return reconstructPath(came_from, start_x, start_y, end_x, end_y, map_width);
    }

    int current_hash = hash(current.x, current.y);
    auto it = g_score.find(current_hash);
    if (it != g_score.end() && it->second < current.g_cost) {
      continue;
    }

    for (const auto& neighbor : getNeighbors(current.x, current.y)) {
      int nx = neighbor.first;
      int ny = neighbor.second;

      if (!isWalkable(map, nx, ny, consider_entities)) {
        continue;
      }

      bool is_diagonal = (nx != current.x && ny != current.y);
      float move_cost = is_diagonal ? 1.41421356f : 1.0f;
      float tentative_g = current.g_cost + move_cost;

      int neighbor_hash = hash(nx, ny);
      auto g_it = g_score.find(neighbor_hash);

      if (g_it == g_score.end() || tentative_g < g_it->second) {
        came_from[neighbor_hash] = {current.x, current.y};
        g_score[neighbor_hash] = tentative_g;

        float h = heuristic(nx, ny, end_x, end_y);
        PathNode node{nx, ny, tentative_g, h, current.x, current.y};
        open_set.push(node);
      }
    }
  }

  return {};
}

float Pathfinding::heuristic(int x1, int y1, int x2, int y2) {
  int dx = std::abs(x1 - x2);
  int dy = std::abs(y1 - y2);
  return static_cast<float>(dx + dy) + (1.41421356f - 2.0f) * std::min(dx, dy);
}

bool Pathfinding::isWalkable(const Map& map, int x, int y, bool consider_entities) const {
  if (!map.isValidPosition(x, y)) {
    return false;
  }

  const auto& cell = map.getCell(x, y);
  if (!cell.isPassable()) {
    return false;
  }

  if (consider_entities && cell.hasObject()) {
    return false;
  }

  return true;
}

std::vector<std::pair<int, int>> Pathfinding::getNeighbors(int x, int y) const {
  return {
    {x, y - 1},
    {x + 1, y - 1},
    {x + 1, y},
    {x + 1, y + 1},
    {x, y + 1},
    {x - 1, y + 1},
    {x - 1, y},
    {x - 1, y - 1}
  };
}

std::vector<std::pair<int, int>> Pathfinding::reconstructPath(
    const std::unordered_map<int, std::pair<int, int>>& came_from,
    int start_x, int start_y,
    int end_x, int end_y,
    int map_width) const {

  std::vector<std::pair<int, int>> path;
  auto hash = [map_width](int x, int y) {
    return y * map_width + x;
  };

  int current_x = end_x;
  int current_y = end_y;

  while (current_x != start_x || current_y != start_y) {
    path.insert(path.begin(), {current_x, current_y});

    int current_hash = hash(current_x, current_y);
    auto it = came_from.find(current_hash);
    if (it == came_from.end()) {
      return {};
    }

    current_x = it->second.first;
    current_y = it->second.second;
  }

  return path;
}

}  // namespace strategium
