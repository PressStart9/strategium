#pragma once

#include "strategium/core/entity.h"
#include "strategium/core/types.h"

namespace strategium {

class Building : public Entity {
public:
  Building() = default;

  BuildingType getBuildingType() const { return building_type_; }
  int getBuildWidth() const { return build_width_; }
  int getBuildHeight() const { return build_height_; }
  bool isComplete() const { return is_complete_; }

  void setBuildingType(BuildingType type) { building_type_ = type; }
  void setDimensions(int width, int height) { build_width_ = width; build_height_ = height; }
  void setComplete(bool complete) { is_complete_ = complete; }

  void update(int tick) override;

protected:
  BuildingType building_type_ = BuildingType::None;
  int build_width_ = 1;
  int build_height_ = 1;
  bool is_complete_ = true;
};

class MainHall : public Building {
public:
  MainHall();

  int getProductionCooldown() const { return production_cooldown_; }
  int getTicksSinceLastProduction() const { return ticks_since_last_production_; }

  void setProductionCooldown(int cooldown) { production_cooldown_ = cooldown; }
  void resetProductionTimer() { ticks_since_last_production_ = 0; }
  void incrementProductionTimer() { ++ticks_since_last_production_; }

  bool canProduce() const;
  void update(int tick) override;

private:
  int production_cooldown_ = 10;
  int ticks_since_last_production_ = 0;
};

class Wall : public Building {
public:
  Wall();

  void update(int tick) override;
};

class Storage : public Building {
public:
  Storage();

  int getResourceBonus() const { return resource_bonus_; }

  void update(int tick) override;

private:
  int resource_bonus_ = 50;
};

class Barracks : public Building {
public:
  Barracks();

  int getProductionCooldown() const { return production_cooldown_; }
  int getTicksSinceLastProduction() const { return ticks_since_last_production_; }

  void setProductionCooldown(int cooldown) { production_cooldown_ = cooldown; }
  void resetProductionTimer() { ticks_since_last_production_ = 0; }
  void incrementProductionTimer() { ++ticks_since_last_production_; }

  bool canProduce() const;
  void update(int tick) override;

private:
  int production_cooldown_ = 15;
  int ticks_since_last_production_ = 0;
};

}  // namespace strategium
