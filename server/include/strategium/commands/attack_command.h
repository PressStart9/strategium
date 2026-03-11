#pragma once

#include "strategium/core/command.h"

namespace strategium {

class AttackCommand : public Command {
public:
  AttackCommand() = default;

  uint64_t getAttackerId() const { return attacker_id_; }
  uint64_t getTargetId() const { return target_id_; }

  void setAttackerId(uint64_t id) { attacker_id_ = id; }
  void setTargetId(uint64_t id) { target_id_ = id; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t attacker_id_ = 0;
  uint64_t target_id_ = 0;
};

}  // namespace strategium
