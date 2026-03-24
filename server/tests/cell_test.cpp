#include <gtest/gtest.h>
#include "strategium/world/cell.h"

using namespace strategium;

TEST(CellTest, DefaultStateAndBasicProperties) {
  Cell cell;
  EXPECT_EQ(cell.getType(), CellType::Surface);
  EXPECT_TRUE(cell.isPassable());
  EXPECT_EQ(cell.getDurability(), 0);
  EXPECT_FALSE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 0);
  EXPECT_FALSE(cell.hasResource());
}

TEST(CellTest, CellTypeConfigurations) {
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
  ResourceNode resource;
  resource.type = ResourceType::Stone;
  resource.amount = 100;
  stone.setResourceNode(resource);
  
  EXPECT_EQ(stone.getType(), CellType::Stone);
  EXPECT_FALSE(stone.isPassable());
  EXPECT_TRUE(stone.hasResource());
  EXPECT_EQ(stone.getResourceNode()->amount, 100);

  Cell water;
  water.setType(CellType::Water);
  water.setPassable(false);
  EXPECT_EQ(water.getType(), CellType::Water);
  EXPECT_FALSE(water.isPassable());

  Cell building;
  building.setType(CellType::Building);
  building.setPassable(false);
  building.setObjectId(42);
  EXPECT_TRUE(building.hasObject());
  EXPECT_EQ(building.getObjectId(), 42);
}

TEST(CellTest, ObjectManagement) {
  Cell cell;
  
  cell.setObjectId(100);
  EXPECT_TRUE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 100);
  
  cell.setObjectId(200);
  EXPECT_EQ(cell.getObjectId(), 200);
  
  cell.clearObject();
  EXPECT_FALSE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), 0);
}

TEST(CellTest, FogOfWar_DefaultHidden) {
  Cell cell;
  
  EXPECT_FALSE(cell.isVisible(1));
  EXPECT_FALSE(cell.isVisible(2));
  EXPECT_FALSE(cell.isExplored(1));
}

TEST(CellTest, FogOfWar_VisibilityStates) {
  Cell cell;
  const int player_id = 1;
  
  EXPECT_EQ(cell.getVisibility(player_id), FogVisibility::Hidden);
  
  cell.setVisibility(player_id, FogVisibility::Explored);
  EXPECT_EQ(cell.getVisibility(player_id), FogVisibility::Explored);
  EXPECT_TRUE(cell.isExplored(player_id));
  EXPECT_FALSE(cell.isVisible(player_id));
  
  cell.setVisibility(player_id, FogVisibility::Visible);
  EXPECT_EQ(cell.getVisibility(player_id), FogVisibility::Visible);
  EXPECT_TRUE(cell.isVisible(player_id));
  EXPECT_TRUE(cell.isExplored(player_id));
  
  cell.setVisibility(player_id, FogVisibility::Explored);
  EXPECT_TRUE(cell.isExplored(player_id));
  EXPECT_FALSE(cell.isVisible(player_id));
}

TEST(CellTest, FogOfWar_MultiplePlayers) {
  Cell cell;
  
  cell.setVisibility(1, FogVisibility::Visible);
  cell.setVisibility(2, FogVisibility::Hidden);
  cell.setVisibility(3, FogVisibility::Explored);
  
  EXPECT_TRUE(cell.isVisible(1));
  EXPECT_FALSE(cell.isVisible(2));
  EXPECT_FALSE(cell.isVisible(3));
  
  EXPECT_TRUE(cell.isExplored(1));
  EXPECT_FALSE(cell.isExplored(2));
  EXPECT_TRUE(cell.isExplored(3));
}

TEST(CellTest, ResourceNode_BasicOperations) {
  Cell cell;
  
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 150;
  node.max_amount = 200;
  
  cell.setResourceNode(node);
  
  EXPECT_TRUE(cell.hasResource());
  EXPECT_EQ(cell.getResourceNode()->type, ResourceType::Stone);
  EXPECT_EQ(cell.getResourceNode()->amount, 150);
  EXPECT_FALSE(cell.getResourceNode()->isDepleted());
}

TEST(CellTest, ResourceNode_Depletion) {
  Cell cell;
  
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 50;
  cell.setResourceNode(node);
  
  EXPECT_TRUE(cell.hasResource());
  EXPECT_FALSE(cell.getResourceNode()->isDepleted());
  
  node.amount = 0;
  cell.setResourceNode(node);
  
  EXPECT_FALSE(cell.hasResource());
  EXPECT_TRUE(cell.getResourceNode()->isDepleted());
}

TEST(CellTest, ResourceNode_ClearResource) {
  Cell cell;
  
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 100;
  cell.setResourceNode(node);
  
  EXPECT_TRUE(cell.hasResource());
  
  cell.clearResourceNode();
  
  EXPECT_FALSE(cell.hasResource());
  EXPECT_EQ(cell.getResourceNode(), nullptr);
}

TEST(CellTest, CellWithBuilding_ObjectIdBinding) {
  Cell cell;
  const uint64_t building_id = 1001;
  
  cell.setType(CellType::Building);
  cell.setPassable(false);
  cell.setObjectId(building_id);
  
  EXPECT_TRUE(cell.hasObject());
  EXPECT_EQ(cell.getObjectId(), building_id);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_EQ(cell.getType(), CellType::Building);
}

TEST(CellTest, CellWithResource_StoneDeposit) {
  Cell cell;
  
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  cell.setDurability(200);
  
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 200;
  node.max_amount = 200;
  cell.setResourceNode(node);
  
  EXPECT_EQ(cell.getType(), CellType::Stone);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_EQ(cell.getDurability(), 200);
  EXPECT_TRUE(cell.hasResource());
  EXPECT_EQ(cell.getResourceNode()->amount, 200);
}

TEST(CellTest, Cell_ResourceExhaustionDoesNotAffectType) {
  Cell cell;
  
  cell.setType(CellType::Stone);
  cell.setPassable(false);
  
  ResourceNode node;
  node.type = ResourceType::Stone;
  node.amount = 0;
  cell.setResourceNode(node);
  
  EXPECT_EQ(cell.getType(), CellType::Stone);
  EXPECT_FALSE(cell.isPassable());
  EXPECT_FALSE(cell.hasResource());
}

TEST(CellTest, EdgeCases_MaxDurability) {
  Cell cell;
  cell.setDurability(2147483647);
  EXPECT_EQ(cell.getDurability(), 2147483647);
}

TEST(CellTest, EdgeCases_ZeroDurability) {
  Cell cell;
  cell.setDurability(0);
  EXPECT_EQ(cell.getDurability(), 0);
}

TEST(CellTest, EdgeCases_MaxObjectId) {
  Cell cell;
  cell.setObjectId(18446744073709551615ULL);
  EXPECT_EQ(cell.getObjectId(), 18446744073709551615ULL);
}

TEST(CellTest, EdgeCases_NegativeVisibilityPlayerId) {
  Cell cell;
  
  cell.setVisibility(-1, FogVisibility::Visible);
  EXPECT_EQ(cell.getVisibility(-1), FogVisibility::Visible);
}
