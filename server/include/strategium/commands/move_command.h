#pragma once

#include "strategium/core/command.h"

namespace strategium {

class MoveCommand : public Command {
public:
  MoveCommand() = default;

  uint64_t getUnitId() const { return unit_id_; }
  int getTargetX() const { return target_x_; }
  int getTargetY() const { return target_y_; }

  void setUnitId(uint64_t id) { unit_id_ = id; }
  void setTarget(int x, int y) { target_x_ = x; target_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t unit_id_ = 0;
  int target_x_ = 0;
  int target_y_ = 0;
};

}  // namespace strategium
