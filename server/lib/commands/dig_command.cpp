#include "strategium/commands/dig_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"
#include "strategium/world/pathfinding.h"

namespace strategium {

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
