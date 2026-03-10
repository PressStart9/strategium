#pragma once

#include <vector>
#include <string>
#include "strategium/world/cell.h"

namespace strategium {

class Map {
public:
  Map() = default;
  Map(int width, int height);

  int getWidth() const { return width_; }
  int getHeight() const { return height_; }

  const Cell& getCell(int x, int y) const;
  Cell& getCell(int x, int y);

  bool isValidPosition(int x, int y) const;
  bool isPassable(int x, int y) const;

  bool loadFromFile(const std::string& filename);
  void generate(int width, int height);
  void generate(int width, int height, bool with_resources);

  void setCell(int x, int y, const Cell& cell);

private:
  int width_ = 0;
  int height_ = 0;
  std::vector<Cell> cells_;
};

}  // namespace strategium
