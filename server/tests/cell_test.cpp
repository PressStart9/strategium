#include <gtest/gtest.h>
#include "strategium/world/cell.h"

using namespace strategium;

TEST(CellTest, DefaultConstructor) {
  Cell cell;
  EXPECT_EQ(cell.getType(), CellType::Surface);
  EXPECT_TRUE(cell.isPassable());
  EXPECT_EQ(cell.getDurability(), 0);
  EXPECT_FALSE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 0);
}

TEST(CellTest, CellTypesConfiguration) {
  Cell wall;
  wall.setType(CellType::Wall);
  wall.setPassable(false);
  wall.setDurability(100);
  EXPECT_EQ(wall.getType(), CellType::Wall);
  EXPECT_FALSE(wall.isPassable());
  EXPECT_EQ(wall.getDurability(), 100);

  Cell stone;
  stone.setType(CellType::Stone);
  stone.setPassable(false);
  stone.setDurability(200);
  EXPECT_EQ(stone.getType(), CellType::Stone);
  EXPECT_FALSE(stone.isPassable());
  EXPECT_EQ(stone.getDurability(), 200);

  Cell water;
  water.setType(CellType::Water);
  water.setPassable(false);
  EXPECT_EQ(water.getType(), CellType::Water);
  EXPECT_FALSE(water.isPassable());

  Cell surface;
  surface.setType(CellType::Surface);
  surface.setPassable(true);
  EXPECT_EQ(surface.getType(), CellType::Surface);
  EXPECT_TRUE(surface.isPassable());

  Cell building;
  building.setType(CellType::Building);
  building.setPassable(false);
  building.setObjectId(100);
  EXPECT_EQ(building.getType(), CellType::Building);
  EXPECT_FALSE(building.isPassable());
  EXPECT_TRUE(building.hasObject());
  EXPECT_EQ(building.getObjectId(), 100);
}

TEST(CellTest, ObjectManagement) {
  Cell cell;
  
  cell.setObjectId(42);
  EXPECT_TRUE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 42);

  cell.setObjectId(100);
  EXPECT_EQ(cell.getObjectId(), 100);

  cell.clearObject();
  EXPECT_FALSE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 0);
}

TEST(CellTest, DurabilityEdgeCases) {
  Cell cell;
  
  cell.setDurability(0);
  EXPECT_EQ(cell.getDurability(), 0);

  cell.setDurability(-10);
  EXPECT_EQ(cell.getDurability(), -10);

  cell.setDurability(2147483647);
  EXPECT_EQ(cell.getDurability(), 2147483647);
}

TEST(CellTest, MaxUint64ObjectId) {
  Cell cell;
  cell.setObjectId(18446744073709551615ULL);
  EXPECT_EQ(cell.getObjectId(), 18446744073709551615ULL);
}
