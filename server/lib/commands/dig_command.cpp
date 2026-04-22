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
  worker->clearResourceTarget();

  auto& map = game_state_->getWorld().getMap();
  if (!map.isValidPosition(target_x_, target_y_)) return false;

  auto& cell = map.getCell(target_x_, target_y_);
  if (cell.getType() != CellType::Wall || cell.getDurability() <= 0) return false;

  Pathfinding pathfinding;
  std::vector<std::pair<int, int>> path;

  path = pathfinding.findPath(
      map,
      worker->getX(), worker->getY(),
      target_x_, target_y_,
      true);

  if (path.empty() && (target_x_ != worker->getX() || target_y_ != worker->getY())) {
    std::vector<std::pair<int, int>> directions = {
      {0, -1}, {1, 0}, {0, 1}, {-1, 0}
    };
    
    for (const auto& dir : directions) {
      int adj_x = target_x_ + dir.first;
      int adj_y = target_y_ + dir.second;
      
      if (map.isValidPosition(adj_x, adj_y)) {
        const auto& adj_cell = map.getCell(adj_x, adj_y);
        if (adj_cell.isPassable() && !adj_cell.hasObject()) {
          path = pathfinding.findPath(
              map,
              worker->getX(), worker->getY(),
              adj_x, adj_y,
              true);
          if (!path.empty()) {
            break;
          }
        }
      }
    }
  }

  if (path.empty() && (target_x_ != worker->getX() || target_y_ != worker->getY())) {
    return false;
  }

  worker->setPath(path);
  worker->setTarget(target_x_, target_y_);
  worker->setState(UnitState::Moving);
  worker->setCurrentCommandId(static_cast<int>(id_));

  return true;
}

}  // namespace strategium
