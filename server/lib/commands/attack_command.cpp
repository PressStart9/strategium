#include "strategium/commands/attack_command.h"
#include "strategium/game/game_state.h"
#include "strategium/world/world.h"
#include "strategium/world/unit.h"

namespace strategium {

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

}  // namespace strategium
