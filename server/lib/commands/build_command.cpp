#include "strategium/commands/build_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/world/pathfinding.h"

namespace strategium {

bool BuildCommand::validate() const {
  return builder_id_ != 0 && building_type_ != BuildingType::None;
}

bool BuildCommand::execute() {
  if (!game_state_) return false;

  auto* builder = dynamic_cast<Worker*>(game_state_->getWorld().getEntity(builder_id_));
  if (!builder || builder->getOwnerId() != player_id_) return false;

  auto& map = game_state_->getWorld().getMap();
  if (!map.isValidPosition(build_x_, build_y_)) return false;

  Player* player = game_state_->getPlayer(player_id_);
  if (!player) return false;

  int food_cost = 0;
  int stone_cost = 0;
  int width = 1;
  int height = 1;

  switch (building_type_) {
    case BuildingType::MainHall:
      food_cost = 0; stone_cost = 100; width = 3; height = 3;
      break;
    case BuildingType::Wall:
      food_cost = 0; stone_cost = 10; width = 1; height = 1;
      break;
    case BuildingType::Storage:
      food_cost = 50; stone_cost = 50; width = 2; height = 2;
      break;
    case BuildingType::Barracks:
      food_cost = 100; stone_cost = 100; width = 2; height = 2;
      break;
    default:
      return false;
  }

  if (!player->getResources().canAfford(food_cost, stone_cost)) return false;

  for (int dy = 0; dy < height; ++dy) {
    for (int dx = 0; dx < width; ++dx) {
      int x = build_x_ + dx;
      int y = build_y_ + dy;
      if (!map.isValidPosition(x, y) || !map.getCell(x, y).isPassable() || map.getCell(x, y).hasObject()) {
        return false;
      }
    }
  }

  player->spendResources(food_cost, stone_cost);

  std::shared_ptr<Building> building;
  switch (building_type_) {
    case BuildingType::MainHall:
      building = std::make_shared<MainHall>();
      break;
    case BuildingType::Wall:
      building = std::make_shared<Wall>();
      break;
    case BuildingType::Storage:
      building = std::make_shared<Storage>();
      break;
    case BuildingType::Barracks:
      building = std::make_shared<Barracks>();
      break;
    default:
      return false;
  }

  building->setOwnerId(player_id_);
  building->setPosition(build_x_, build_y_);
  building->setBuildingType(building_type_);
  building->setDimensions(width, height);
  building->setComplete(false);

  game_state_->getWorld().addEntity(building);
  player->addEntityId(building->getId());

  for (int dy = 0; dy < height; ++dy) {
    for (int dx = 0; dx < width; ++dx) {
      auto& cell = map.getCell(build_x_ + dx, build_y_ + dy);
      cell.setType(CellType::Building);
      cell.setPassable(false);
      cell.setObjectId(building->getId());
    }
  }

  builder->setState(UnitState::Idle);
  builder->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

}  // namespace strategium
