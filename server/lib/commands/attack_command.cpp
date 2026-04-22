#include "strategium/commands/attack_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/building.h"
#include "strategium/world/world.h"
#include "strategium/world/pathfinding.h"
#include "strategium/world/unit.h"

#include <algorithm>

namespace strategium {

namespace {

int distanceSquaredToTargetFootprint(const Entity& attacker, const Entity& target)
{
  if (const auto* building = dynamic_cast<const Building*>(&target)) {
    const int nearest_x = std::clamp(attacker.getX(), building->getX(), building->getX() + building->getBuildWidth() - 1);
    const int nearest_y = std::clamp(attacker.getY(), building->getY(), building->getY() + building->getBuildHeight() - 1);
    const int dx = nearest_x - attacker.getX();
    const int dy = nearest_y - attacker.getY();
    return dx * dx + dy * dy;
  }

  const int dx = target.getX() - attacker.getX();
  const int dy = target.getY() - attacker.getY();
  return dx * dx + dy * dy;
}

}  // namespace

bool AttackCommand::validate() const {
  return attacker_id_ != 0 && target_id_ != 0;
}

bool AttackCommand::execute() {
  if (!game_state_) return false;

  auto* attacker = dynamic_cast<Warrior*>(game_state_->getWorld().getEntity(attacker_id_));
  if (!attacker || attacker->getOwnerId() != player_id_) return false;

  auto* target = game_state_->getWorld().getEntity(target_id_);
  if (!target) return false;

  auto& world = game_state_->getWorld();
  const int distance_sq = distanceSquaredToTargetFootprint(*attacker, *target);
  const int range = attacker->getAttackRange();

  attacker->setTargetEntityId(target_id_);
  attacker->setCurrentCommandId(static_cast<int>(id_));

  if (distance_sq <= range * range) {
    attacker->setState(UnitState::Fighting);
    return true;
  }

  Pathfinding pathfinding;
  std::vector<std::pair<int, int>> best_path;
  std::pair<int, int> best_cell{-1, -1};

  std::vector<std::pair<int, int>> candidates;
  if (const auto* building = dynamic_cast<const Building*>(target)) {
    const int left = building->getX() - 1;
    const int right = building->getX() + building->getBuildWidth();
    const int top = building->getY() - 1;
    const int bottom = building->getY() + building->getBuildHeight();
    for (int y = top; y <= bottom; ++y) {
      for (int x = left; x <= right; ++x) {
        const bool on_border = x == left || x == right || y == top || y == bottom;
        if (on_border) {
          candidates.push_back({x, y});
        }
      }
    }
  } else {
    const std::vector<std::pair<int, int>> directions = {
        {0, -1}, {1, 0}, {0, 1}, {-1, 0}
    };
    for (const auto& [offset_x, offset_y] : directions) {
      candidates.push_back({target->getX() + offset_x, target->getY() + offset_y});
    }
  }

  for (const auto& [candidate_x, candidate_y] : candidates) {
    if (!world.getMap().isValidPosition(candidate_x, candidate_y)) {
      continue;
    }

    const auto& cell = world.getMap().getCell(candidate_x, candidate_y);
    if (!cell.isPassable() || cell.hasObject() || world.isCellOccupiedByUnit(candidate_x, candidate_y, attacker->getId())) {
      continue;
    }

    auto path = pathfinding.findPath(
        world.getMap(),
        attacker->getX(),
        attacker->getY(),
        candidate_x,
        candidate_y,
        true);

    if (path.empty()) {
      continue;
    }

    if (best_path.empty() || path.size() < best_path.size()) {
      best_path = std::move(path);
      best_cell = {candidate_x, candidate_y};
    }
  }

  if (best_path.empty()) {
    return false;
  }

  attacker->setTarget(best_cell.first, best_cell.second);
  attacker->setPath(best_path);
  attacker->setState(UnitState::Moving);
  return true;
}

}  // namespace strategium
