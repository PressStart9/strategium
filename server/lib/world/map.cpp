#include "strategium/world/map.h"
#include <fstream>
#include <sstream>
#include <cstdlib>

namespace strategium {

Map::Map(int width, int height) : width_(width), height_(height) {
  cells_.resize(width_ * height_);
}

const Cell& Map::getCell(int x, int y) const {
  return cells_[y * width_ + x];
}

Cell& Map::getCell(int x, int y) {
  return cells_[y * width_ + x];
}

bool Map::isValidPosition(int x, int y) const {
  return x >= 0 && x < width_ && y >= 0 && y < height_;
}

bool Map::isPassable(int x, int y) const {
  if (!isValidPosition(x, y)) {
    return false;
  }
  return getCell(x, y).isPassable();
}

void Map::setCell(int x, int y, const Cell& cell) {
  if (isValidPosition(x, y)) {
    cells_[y * width_ + x] = cell;
  }
}

bool Map::loadFromFile(const std::string& filename) {
  std::ifstream file(filename);
  if (!file.is_open()) {
    return false;
  }

  std::string line;
  std::getline(file, line);
  std::istringstream iss(line);
  iss >> width_ >> height_;

  cells_.resize(width_ * height_);

  for (int y = 0; y < height_; ++y) {
    std::getline(file, line);
    for (int x = 0; x < width_ && x < static_cast<int>(line.size()); ++x) {
      Cell cell;
      switch (line[x]) {
        case '.':
          cell.setType(CellType::Surface);
          cell.setPassable(true);
          break;
        case '#':
          cell.setType(CellType::Wall);
          cell.setPassable(false);
          cell.setDurability(100);
          break;
        case 'S':
          cell.setType(CellType::Stone);
          cell.setPassable(false);
          cell.setDurability(200);
          break;
        case '~':
          cell.setType(CellType::Water);
          cell.setPassable(false);
          break;
        case 'B':
          cell.setType(CellType::Building);
          cell.setPassable(false);
          break;
        default:
          cell.setType(CellType::Surface);
          cell.setPassable(true);
          break;
      }
      setCell(x, y, cell);
    }
  }

  return true;
}

void Map::generate(int width, int height) {
  generate(width, height, false);
}

void Map::generate(int width, int height, bool with_resources) {
  width_ = width;
  height_ = height;
  cells_.resize(width_ * height_);

  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      Cell cell;
      cell.setType(CellType::Surface);
      cell.setPassable(true);
      setCell(x, y, cell);
    }
  }

  if (with_resources) {
    int wall_clusters = (width_ * height_) / 90;
    for (int i = 0; i < wall_clusters; ++i) {
      const int start_x = std::rand() % width_;
      const int start_y = std::rand() % height_;
      const bool horizontal = (std::rand() % 2) == 0;
      const int length = 2 + (std::rand() % 4);

      for (int step = 0; step < length; ++step) {
        const int x = start_x + (horizontal ? step : 0);
        const int y = start_y + (horizontal ? 0 : step);
        if (!isValidPosition(x, y)) {
          break;
        }

        Cell& cell = getCell(x, y);
        if (cell.getType() != CellType::Surface || cell.hasObject() || cell.hasResource()) {
          continue;
        }
        cell.setType(CellType::Wall);
        cell.setPassable(false);
        cell.setDurability(100);
      }
    }

    int stone_deposits = (width_ * height_) / 28;
    for (int i = 0; i < stone_deposits; ++i) {
      int x = std::rand() % width_;
      int y = std::rand() % height_;
      
      Cell& cell = getCell(x, y);
      if (cell.getType() == CellType::Surface) {
        cell.setType(CellType::Stone);
        cell.setPassable(false);
        cell.setDurability(200);
        ResourceNode node;
        node.type = ResourceType::Stone;
        node.amount = 50 + (std::rand() % 100);
        cell.setResourceNode(node);
      }
    }

    int food_deposits = (width_ * height_) / 34;
    for (int i = 0; i < food_deposits; ++i) {
      int x = std::rand() % width_;
      int y = std::rand() % height_;

      Cell& cell = getCell(x, y);
      if (cell.getType() == CellType::Surface && !cell.hasObject() && !cell.hasResource()) {
        ResourceNode node;
        node.type = ResourceType::Food;
        node.amount = 40 + (std::rand() % 80);
        cell.setResourceNode(node);
      }
    }
  }
}

}  // namespace strategium
