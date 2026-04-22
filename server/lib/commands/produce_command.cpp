#include "strategium/commands/produce_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"

namespace strategium {

namespace {

std::pair<int, int> findSpawnCell(const World& world, const Building& building)
{
  return world.findNearestFreeCellAroundBuilding(building, 8);
}

}  // namespace

bool ProduceCommand::validate() const {
  return building_id_ != 0 && unit_type_ != UnitType::None;
}

bool ProduceCommand::execute() {
  if (!game_state_) return false;

  auto* building = dynamic_cast<Building*>(game_state_->getWorld().getEntity(building_id_));
  if (!building || building->getOwnerId() != player_id_) return false;
  if (!building->isComplete()) return false;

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

  bool can_produce = false;
  auto* main_hall = dynamic_cast<MainHall*>(building);
  auto* barracks = dynamic_cast<Barracks*>(building);

  if (main_hall) {
    can_produce = (unit_type_ == UnitType::Worker) && main_hall->canProduce();
  } else if (barracks) {
    can_produce = (unit_type_ == UnitType::Warrior) && barracks->canProduce();
  } else {
    return false;
  }

  if (!can_produce) return false;

  std::shared_ptr<Unit> unit;
  if (unit_type_ == UnitType::Worker) {
    unit = std::make_shared<Worker>();
  } else {
    unit = std::make_shared<Warrior>();
  }

  const auto [spawn_x, spawn_y] = findSpawnCell(game_state_->getWorld(), *building);
  if (spawn_x < 0 || spawn_y < 0) return false;
  if (!player->getResources().canAfford(food_cost, stone_cost)) return false;

  player->spendResources(food_cost, stone_cost);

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

}  // namespace strategium
