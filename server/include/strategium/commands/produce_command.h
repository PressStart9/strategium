#pragma once

#include "strategium/core/command.h"

namespace strategium {

class ProduceCommand : public Command {
public:
  ProduceCommand() = default;

  uint64_t getBuildingId() const { return building_id_; }
  UnitType getUnitType() const { return unit_type_; }

  void setBuildingId(uint64_t id) { building_id_ = id; }
  void setUnitType(UnitType type) { unit_type_ = type; }

  bool validate() const override;
  bool execute() override;

private:
  uint64_t building_id_ = 0;
  UnitType unit_type_ = UnitType::None;
};

}  // namespace strategium
