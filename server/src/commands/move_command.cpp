#include "strategium/commands/move_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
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

}  // namespace strategium
