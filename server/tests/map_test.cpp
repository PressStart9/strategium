#include <gtest/gtest.h>
#include "strategium/world/map.h"
#include <fstream>
#include <set>

using namespace strategium;

TEST(MapTest, DefaultConstructor) {
  Map map;
  EXPECT_EQ(map.getWidth(), 0);
  EXPECT_EQ(map.getHeight(), 0);
}

TEST(MapTest, ConstructorWithSize) {
  Map map(10, 5);
  EXPECT_EQ(map.getWidth(), 10);
  EXPECT_EQ(map.getHeight(), 5);
}

TEST(MapTest, IsValidPosition) {
  Map map(10, 5);

  EXPECT_TRUE(map.isValidPosition(0, 0));
  EXPECT_TRUE(map.isValidPosition(9, 4));
  EXPECT_TRUE(map.isValidPosition(5, 2));

  EXPECT_FALSE(map.isValidPosition(-1, 0));
  EXPECT_FALSE(map.isValidPosition(0, -1));
  EXPECT_FALSE(map.isValidPosition(10, 0));
  EXPECT_FALSE(map.isValidPosition(0, 5));
  EXPECT_FALSE(map.isValidPosition(10, 5));
}

TEST(MapTest, IsPassable) {
  Map map(10, 5);

  EXPECT_TRUE(map.isPassable(0, 0));
  EXPECT_TRUE(map.isPassable(9, 4));

  Cell wall;
  wall.setType(CellType::Wall);
  wall.setPassable(false);
  map.setCell(5, 2, wall);

  EXPECT_FALSE(map.isPassable(5, 2));
}

TEST(MapTest, IsPassableInvalidPosition) {
  Map map(10, 5);
  EXPECT_FALSE(map.isPassable(-1, 0));
  EXPECT_FALSE(map.isPassable(10, 5));
}

TEST(MapTest, GetCellAccess) {
  Map map(10, 5);

  const Cell& cell = map.getCell(0, 0);
  EXPECT_EQ(cell.getType(), CellType::Surface);
  EXPECT_TRUE(cell.isPassable());
}

TEST(MapTest, SetCellAndGetCellMutable) {
  Map map(10, 5);
  
  Cell& cell = map.getCell(0, 0);
  cell.setType(CellType::Stone);
  
  const Cell& const_cell = map.getCell(0, 0);
  EXPECT_EQ(const_cell.getType(), CellType::Stone);
}

TEST(MapTest, SetCell) {
  Map map(10, 5);

  Cell stone;
  stone.setType(CellType::Stone);
  stone.setPassable(false);
  stone.setDurability(200);

  map.setCell(5, 3, stone);

  const Cell& cell = map.getCell(5, 3);
  EXPECT_EQ(cell.getType(), CellType::Stone);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_EQ(cell.getDurability(), 200);
}

TEST(MapTest, SetCellInvalidPosition) {
  Map map(10, 5);

  Cell stone;
  stone.setType(CellType::Stone);

  map.setCell(-1, 0, stone);
  map.setCell(10, 0, stone);
  map.setCell(0, 5, stone);
  map.setCell(0, -1, stone);

  const Cell& cell = map.getCell(0, 0);
  EXPECT_EQ(cell.getType(), CellType::Surface);
}

TEST(MapTest, GenerateEmptyMap) {
  Map map;
  map.generate(20, 15);

  EXPECT_EQ(map.getWidth(), 20);
  EXPECT_EQ(map.getHeight(), 15);

  for (int y = 0; y < 15; ++y) {
    for (int x = 0; x < 20; ++x) {
      EXPECT_TRUE(map.isPassable(x, y));
      EXPECT_EQ(map.getCell(x, y).getType(), CellType::Surface);
    }
  }
}

TEST(MapTest, GenerateEmptySize) {
  Map map;
  map.generate(0, 0);

  EXPECT_EQ(map.getWidth(), 0);
  EXPECT_EQ(map.getHeight(), 0);
}

TEST(MapTest, GenerateWithResources) {
  Map map;
  map.generate(50, 50, true);

  EXPECT_EQ(map.getWidth(), 50);
  EXPECT_EQ(map.getHeight(), 50);

  int stone_count = 0;
  for (int y = 0; y < 50; ++y) {
    for (int x = 0; x < 50; ++x) {
      const auto& cell = map.getCell(x, y);
      if (cell.getType() == CellType::Stone) {
        stone_count++;
        EXPECT_FALSE(cell.isPassable());
        EXPECT_TRUE(cell.hasResource());
        EXPECT_EQ(cell.getResourceNode()->type, ResourceType::Stone);
        EXPECT_GT(cell.getResourceNode()->amount, 0);
      }
    }
  }

  EXPECT_GT(stone_count, 0);
  EXPECT_LT(stone_count, (50 * 50) / 10);
}

TEST(MapTest, GenerateResourcesAreRandom) {
  Map map1, map2;
  map1.generate(50, 50, true);
  map2.generate(50, 50, true);

  int stone1 = 0, stone2 = 0;
  for (int y = 0; y < 50; ++y) {
    for (int x = 0; x < 50; ++x) {
      if (map1.getCell(x, y).getType() == CellType::Stone) stone1++;
      if (map2.getCell(x, y).getType() == CellType::Stone) stone2++;
    }
  }

  EXPECT_NE(stone1, stone2);
}

TEST(MapTest, LoadFromFile) {
  std::ofstream file("test_map.txt");
  file << "5 3\n";
  file << ".....\n";
  file << ".#S..\n";
  file << ".....\n";
  file.close();

  Map map;
  bool result = map.loadFromFile("test_map.txt");

  EXPECT_TRUE(result);
  EXPECT_EQ(map.getWidth(), 5);
  EXPECT_EQ(map.getHeight(), 3);

  EXPECT_EQ(map.getCell(0, 0).getType(), CellType::Surface);
  EXPECT_EQ(map.getCell(1, 1).getType(), CellType::Wall);
  EXPECT_EQ(map.getCell(2, 1).getType(), CellType::Stone);

  std::remove("test_map.txt");
}

TEST(MapTest, LoadFromFileNonExistent) {
  Map map;
  bool result = map.loadFromFile("non_existent_file.txt");
  EXPECT_FALSE(result);
}

TEST(MapTest, LoadFromFileWithWater) {
  std::ofstream file("test_map_water.txt");
  file << "3 3\n";
  file << ".~.\n";
  file << "~~~\n";
  file << ".~.\n";
  file.close();

  Map map;
  map.loadFromFile("test_map_water.txt");

  EXPECT_EQ(map.getCell(1, 0).getType(), CellType::Water);
  EXPECT_EQ(map.getCell(0, 1).getType(), CellType::Water);
  EXPECT_EQ(map.getCell(1, 1).getType(), CellType::Water);
  EXPECT_EQ(map.getCell(2, 1).getType(), CellType::Water);
  EXPECT_EQ(map.getCell(1, 2).getType(), CellType::Water);
  EXPECT_FALSE(map.isPassable(1, 0));
  EXPECT_FALSE(map.isPassable(0, 1));

  std::remove("test_map_water.txt");
}

TEST(MapTest, LoadFromFileWithBuilding) {
  std::ofstream file("test_map_building.txt");
  file << "3 3\n";
  file << "BBB\n";
  file << "BBB\n";
  file << "...\n";
  file.close();

  Map map;
  map.loadFromFile("test_map_building.txt");

  EXPECT_EQ(map.getCell(0, 0).getType(), CellType::Building);
  EXPECT_EQ(map.getCell(1, 0).getType(), CellType::Building);
  EXPECT_EQ(map.getCell(2, 0).getType(), CellType::Building);
  EXPECT_FALSE(map.isPassable(0, 0));

  std::remove("test_map_building.txt");
}

TEST(MapTest, LoadFromFileWithAllCellTypes) {
  std::ofstream file("test_map_all.txt");
  file << "4 4\n";
  file << ".#S~\n";
  file << ".#S~\n";
  file << ".#S~\n";
  file << "....\n";
  file.close();

  Map map;
  map.loadFromFile("test_map_all.txt");

  EXPECT_EQ(map.getCell(0, 0).getType(), CellType::Surface);
  EXPECT_TRUE(map.isPassable(0, 0));
  
  EXPECT_EQ(map.getCell(1, 0).getType(), CellType::Wall);
  EXPECT_FALSE(map.isPassable(1, 0));
  EXPECT_EQ(map.getCell(1, 0).getDurability(), 100);
  
  EXPECT_EQ(map.getCell(2, 0).getType(), CellType::Stone);
  EXPECT_FALSE(map.isPassable(2, 0));
  EXPECT_EQ(map.getCell(2, 0).getDurability(), 200);
  
  EXPECT_EQ(map.getCell(3, 0).getType(), CellType::Water);
  EXPECT_FALSE(map.isPassable(3, 0));

  std::remove("test_map_all.txt");
}

TEST(MapTest, EdgeCells) {
  Map map(10, 10);

  EXPECT_TRUE(map.isPassable(0, 0));
  EXPECT_TRUE(map.isPassable(9, 0));
  EXPECT_TRUE(map.isPassable(0, 9));
  EXPECT_TRUE(map.isPassable(9, 9));
}

TEST(MapTest, LargeMap) {
  Map map(1000, 1000);

  EXPECT_EQ(map.getWidth(), 1000);
  EXPECT_EQ(map.getHeight(), 1000);
  EXPECT_TRUE(map.isPassable(0, 0));
  EXPECT_TRUE(map.isPassable(999, 999));
}

TEST(MapTest, Map1x1) {
  Map map(1, 1);
  
  EXPECT_EQ(map.getWidth(), 1);
  EXPECT_EQ(map.getHeight(), 1);
  EXPECT_TRUE(map.isPassable(0, 0));
}

TEST(MapTest, MapWide) {
  Map map(100, 1);
  
  EXPECT_EQ(map.getWidth(), 100);
  EXPECT_EQ(map.getHeight(), 1);
  EXPECT_TRUE(map.isPassable(0, 0));
  EXPECT_TRUE(map.isPassable(99, 0));
  EXPECT_FALSE(map.isValidPosition(0, 1));
}

TEST(MapTest, MapTall) {
  Map map(1, 100);
  
  EXPECT_EQ(map.getWidth(), 1);
  EXPECT_EQ(map.getHeight(), 100);
  EXPECT_TRUE(map.isPassable(0, 0));
  EXPECT_TRUE(map.isPassable(0, 99));
  EXPECT_FALSE(map.isValidPosition(1, 0));
}

TEST(MapTest, MultipleCellTypes) {
  Map map(10, 10);

  Cell surface, wall, stone, water, building;
  surface.setType(CellType::Surface);
  surface.setPassable(true);
  wall.setType(CellType::Wall);
  wall.setPassable(false);
  stone.setType(CellType::Stone);
  stone.setPassable(false);
  water.setType(CellType::Water);
  water.setPassable(false);
  building.setType(CellType::Building);
  building.setPassable(false);

  map.setCell(0, 0, surface);
  map.setCell(1, 0, wall);
  map.setCell(2, 0, stone);
  map.setCell(3, 0, water);
  map.setCell(4, 0, building);

  EXPECT_TRUE(map.isPassable(0, 0));
  EXPECT_FALSE(map.isPassable(1, 0));
  EXPECT_FALSE(map.isPassable(2, 0));
  EXPECT_FALSE(map.isPassable(3, 0));
  EXPECT_FALSE(map.isPassable(4, 0));
}

TEST(MapTest, CellDurabilityByType) {
  Map map;
  map.generate(10, 10);
  
  Cell wall;
  wall.setType(CellType::Wall);
  wall.setPassable(false);
  wall.setDurability(100);
  map.setCell(0, 0, wall);
  
  Cell stone;
  stone.setType(CellType::Stone);
  stone.setPassable(false);
  stone.setDurability(200);
  map.setCell(1, 0, stone);
  
  EXPECT_EQ(map.getCell(0, 0).getDurability(), 100);
  EXPECT_EQ(map.getCell(1, 0).getDurability(), 200);
}
