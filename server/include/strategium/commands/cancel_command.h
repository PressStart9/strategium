#pragma once

#include "strategium/core/command.h"

namespace strategium {

class CancelCommand : public Command {
public:
  CancelCommand() = default;

  uint64_t getCommandIdToCancel() const { return command_id_to_cancel_; }

  void setCommandIdToCancel(uint64_t id) { command_id_to_cancel_ = id; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t command_id_to_cancel_ = 0;
};

}  // namespace strategium
