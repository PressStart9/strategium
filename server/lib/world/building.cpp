#include "strategium/world/building.h"

namespace strategium {

void Building::update(int tick) {
  (void)tick;
}

MainHall::MainHall() {
  type_ = EntityType::Building;
  building_type_ = BuildingType::MainHall;
  health_ = 500;
  max_health_ = 500;
  build_width_ = 3;
  build_height_ = 3;
  ticks_since_last_production_ = production_cooldown_;
}

bool MainHall::canProduce() const {
  return ticks_since_last_production_ >= production_cooldown_;
}

void MainHall::update(int tick) {
  Building::update(tick);
  if (is_complete_) {
    incrementProductionTimer();
  }
}

Wall::Wall() {
  type_ = EntityType::Building;
  building_type_ = BuildingType::Wall;
  health_ = 200;
  max_health_ = 200;
  build_width_ = 1;
  build_height_ = 1;
}

void Wall::update(int tick) {
  Building::update(tick);
}

Storage::Storage() {
  type_ = EntityType::Building;
  building_type_ = BuildingType::Storage;
  health_ = 300;
  max_health_ = 300;
  build_width_ = 2;
  build_height_ = 2;
}

void Storage::update(int tick) {
  Building::update(tick);
}

Barracks::Barracks() {
  type_ = EntityType::Building;
  building_type_ = BuildingType::Barracks;
  health_ = 400;
  max_health_ = 400;
  build_width_ = 2;
  build_height_ = 2;
  ticks_since_last_production_ = production_cooldown_;
}

bool Barracks::canProduce() const {
  return ticks_since_last_production_ >= production_cooldown_;
}

void Barracks::update(int tick) {
  Building::update(tick);
  if (is_complete_) {
    incrementProductionTimer();
  }
}

}  // namespace strategium
