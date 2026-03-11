#pragma once

#include "strategium/core/command.h"

namespace strategium {

class BuildCommand : public Command {
public:
  BuildCommand() = default;

  uint64_t getBuilderId() const { return builder_id_; }
  BuildingType getBuildingType() const { return building_type_; }
  int getBuildX() const { return build_x_; }
  int getBuildY() const { return build_y_; }

  void setBuilderId(uint64_t id) { builder_id_ = id; }
  void setBuildingType(BuildingType type) { building_type_ = type; }
  void setBuildPosition(int x, int y) { build_x_ = x; build_y_ = y; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t builder_id_ = 0;
  BuildingType building_type_ = BuildingType::None;
  int build_x_ = 0;
  int build_y_ = 0;
};

}  // namespace strategium
