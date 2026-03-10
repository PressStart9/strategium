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

TEST(CellTest, SetType) {
  Cell cell;
  cell.setType(CellType::Wall);
  EXPECT_EQ(cell.getType(), CellType::Wall);
}

TEST(CellTest, SetPassable) {
  Cell cell;
  cell.setPassable(false);
  EXPECT_FALSE(cell.isPassable());
}

TEST(CellTest, SetDurability) {
  Cell cell;
  cell.setDurability(100);
  EXPECT_EQ(cell.getDurability(), 100);
}

TEST(CellTest, SetObject) {
  Cell cell;
  cell.setObjectId(42);
  EXPECT_TRUE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 42);
}

TEST(CellTest, ClearObject) {
  Cell cell;
  cell.setObjectId(42);
  cell.clearObject();
  EXPECT_FALSE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 0);
}

TEST(CellTest, WallCell) {
  Cell cell;
  cell.setType(CellType::Wall);
  cell.setPassable(false);
  cell.setDurability(100);
  
  EXPECT_EQ(cell.getType(), CellType::Wall);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_EQ(cell.getDurability(), 100);
}

TEST(CellTest, StoneCell) {
  Cell cell;
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  cell.setDurability(200);
  
  EXPECT_EQ(cell.getType(), CellType::Stone);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_EQ(cell.getDurability(), 200);
}

TEST(CellTest, WaterCell) {
  Cell cell;
  cell.setType(CellType::Water);
  cell.setPassable(false);
  
  EXPECT_EQ(cell.getType(), CellType::Water);
  EXPECT_FALSE(cell.isPassable());
}

TEST(CellTest, SurfaceCell) {
  Cell cell;
  cell.setType(CellType::Surface);
  cell.setPassable(true);
  
  EXPECT_EQ(cell.getType(), CellType::Surface);
  EXPECT_TRUE(cell.isPassable());
}

TEST(CellTest, BuildingCell) {
  Cell cell;
  cell.setType(CellType::Building);
  cell.setPassable(false);
  cell.setObjectId(100);
  
  EXPECT_EQ(cell.getType(), CellType::Building);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_TRUE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 100);
}

TEST(CellTest, OverwriteObject) {
  Cell cell;
  cell.setObjectId(1);
  EXPECT_EQ(cell.getObjectId(), 1);
  
  cell.setObjectId(2);
  EXPECT_EQ(cell.getObjectId(), 2);
}

TEST(CellTest, ZeroDurability) {
  Cell cell;
  cell.setDurability(0);
  EXPECT_EQ(cell.getDurability(), 0);
}

TEST(CellTest, NegativeDurability) {
  Cell cell;
  cell.setDurability(-10);
  EXPECT_EQ(cell.getDurability(), -10);
}

TEST(CellTest, MaxIntDurability) {
  Cell cell;
  cell.setDurability(2147483647);
  EXPECT_EQ(cell.getDurability(), 2147483647);
}

TEST(CellTest, MaxUint64ObjectId) {
  Cell cell;
  cell.setObjectId(18446744073709551615ULL);
  EXPECT_EQ(cell.getObjectId(), 18446744073709551615ULL);
}
