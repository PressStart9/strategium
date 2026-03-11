#pragma once

#include "strategium/core/command.h"

namespace strategium {

class GatherCommand : public Command {
public:
  GatherCommand() = default;

  uint64_t getWorkerId() const { return worker_id_; }
  int getTargetX() const { return target_x_; }
  int getTargetY() const { return target_y_; }

  void setWorkerId(uint64_t id) { worker_id_ = id; }
  void setTarget(int x, int y) { target_x_ = x; target_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t worker_id_ = 0;
  int target_x_ = 0;
  int target_y_ = 0;
};

}  // namespace strategium
