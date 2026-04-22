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
  if (auto* worker = dynamic_cast<Worker*>(unit)) {
    worker->clearResourceTarget();
  }

  auto& world = game_state_->getWorld();
  auto [resolved_x, resolved_y] = world.findNearestFreeCell(target_x_, target_y_, 8, unit->getId());
  if (resolved_x < 0 || resolved_y < 0) {
    return false;
  }

  Pathfinding pathfinding;
  auto path = pathfinding.findPath(
      world.getMap(),
      unit->getX(), unit->getY(),
      resolved_x, resolved_y,
      true);

  if (path.empty() && (resolved_x != unit->getX() || resolved_y != unit->getY())) {
    return false;
  }

  unit->setPath(path);
  unit->setTarget(resolved_x, resolved_y);
  unit->setState(UnitState::Moving);
  unit->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

}  // namespace strategium
