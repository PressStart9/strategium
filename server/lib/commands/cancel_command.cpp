#include "strategium/commands/cancel_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"

namespace strategium {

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

}  // namespace strategium
