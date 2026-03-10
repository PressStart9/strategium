#include "strategium/core/command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include "strategium/world/pathfinding.h"

namespace strategium {

bool MoveCommand::validate() const {
  return unit_id_ != 0;
}

bool MoveCommand::execute() {
  if (!game_state_) return false;

  auto* unit = dynamic_cast<Unit*>(game_state_->getWorld().getEntity(unit_id_));
  if (!unit || unit->getOwnerId() != player_id_) return false;

  Pathfinding pathfinding;
  auto path = pathfinding.findPath(
      game_state_->getWorld().getMap(),
      unit->getX(), unit->getY(),
      target_x_, target_y_,
      true);

  if (path.empty() && (target_x_ != unit->getX() || target_y_ != unit->getY())) {
    return false;
  }

  unit->setPath(path);
  unit->setTarget(target_x_, target_y_);
  unit->setState(UnitState::Moving);
  unit->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

bool AttackCommand::validate() const {
  return attacker_id_ != 0 && target_id_ != 0;
}

bool AttackCommand::execute() {
  if (!game_state_) return false;

  auto* attacker = dynamic_cast<Unit*>(game_state_->getWorld().getEntity(attacker_id_));
  if (!attacker || attacker->getOwnerId() != player_id_) return false;

  auto* target = game_state_->getWorld().getEntity(target_id_);
  if (!target) return false;

  attacker->setTargetEntityId(target_id_);
  attacker->setState(UnitState::Fighting);
  attacker->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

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

bool ProduceCommand::validate() const {
  return building_id_ != 0 && unit_type_ != UnitType::None;
}

bool ProduceCommand::execute() {
  if (!game_state_) return false;

  auto* building = dynamic_cast<Building*>(game_state_->getWorld().getEntity(building_id_));
  if (!building || building->getOwnerId() != player_id_) return false;

  Player* player = game_state_->getPlayer(player_id_);
  if (!player) return false;

  int food_cost = 0;
  int stone_cost = 0;

  switch (unit_type_) {
    case UnitType::Worker:
      food_cost = 50; stone_cost = 0;
      break;
    case UnitType::Warrior:
      food_cost = 75; stone_cost = 25;
      break;
    default:
      return false;
  }

  if (!player->getResources().canAfford(food_cost, stone_cost)) return false;

  bool can_produce = false;
  auto* main_hall = dynamic_cast<MainHall*>(building);
  auto* barracks = dynamic_cast<Barracks*>(building);

  if (main_hall) {
    can_produce = main_hall->canProduce();
  } else if (barracks) {
    can_produce = barracks->canProduce();
  } else {
    return false;
  }

  if (!can_produce) return false;

  player->spendResources(food_cost, stone_cost);

  std::shared_ptr<Unit> unit;
  if (unit_type_ == UnitType::Worker) {
    unit = std::make_shared<Worker>();
  } else {
    unit = std::make_shared<Warrior>();
  }

  int spawn_x = building->getX() + building->getBuildWidth() / 2;
  int spawn_y = building->getY() + building->getBuildHeight() / 2;

  unit->setOwnerId(player_id_);
  unit->setPosition(spawn_x, spawn_y);

  game_state_->getWorld().addEntity(unit);
  player->addEntityId(unit->getId());

  if (main_hall) {
    main_hall->resetProductionTimer();
  } else if (barracks) {
    barracks->resetProductionTimer();
  }

  return true;
}

bool CancelCommand::validate() const {
  return command_id_to_cancel_ != 0;
}

bool CancelCommand::execute() {
  if (!game_state_) return false;

  Player* player = game_state_->getPlayer(player_id_);
  if (!player) return false;

  for (uint64_t entity_id : player->getEntityIds()) {
    auto* unit = dynamic_cast<Unit*>(game_state_->getWorld().getEntity(entity_id));
    if (unit && unit->getCurrentCommandId() == static_cast<int>(command_id_to_cancel_)) {
      unit->setState(UnitState::Idle);
      unit->setCurrentCommandId(-1);
      unit->clearPath();
      unit->clearTarget();
      return true;
    }
  }

  return false;
}

bool GatherCommand::validate() const {
  return worker_id_ != 0;
}

bool GatherCommand::execute() {
  if (!game_state_) return false;

  auto* worker = dynamic_cast<Worker*>(game_state_->getWorld().getEntity(worker_id_));
  if (!worker || worker->getOwnerId() != player_id_) return false;

  auto& map = game_state_->getWorld().getMap();
  if (!map.isValidPosition(target_x_, target_y_)) return false;

  const auto& cell = map.getCell(target_x_, target_y_);
  if (cell.getType() != CellType::Stone || !cell.hasResource()) return false;

  Pathfinding pathfinding;
  auto path = pathfinding.findPath(
      map,
      worker->getX(), worker->getY(),
      target_x_, target_y_,
      true);

  if (path.empty()) return false;

  worker->setPath(path);
  worker->setTarget(target_x_, target_y_);
  worker->setState(UnitState::Working);
  worker->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

bool DigCommand::validate() const {
  return worker_id_ != 0;
}

bool DigCommand::execute() {
  if (!game_state_) return false;

  auto* worker = dynamic_cast<Worker*>(game_state_->getWorld().getEntity(worker_id_));
  if (!worker || worker->getOwnerId() != player_id_) return false;

  auto& map = game_state_->getWorld().getMap();
  if (!map.isValidPosition(target_x_, target_y_)) return false;

  auto& cell = map.getCell(target_x_, target_y_);
  if (cell.getType() != CellType::Wall || cell.getDurability() <= 0) return false;

  Pathfinding pathfinding;
  auto path = pathfinding.findPath(
      map,
      worker->getX(), worker->getY(),
      target_x_, target_y_,
      true);

  if (path.empty() && (target_x_ != worker->getX() || target_y_ != worker->getY())) {
    return false;
  }

  worker->setPath(path);
  worker->setTarget(target_x_, target_y_);
  worker->setState(UnitState::Working);
  worker->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

}  // namespace strategium
