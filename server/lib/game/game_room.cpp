#include "strategium/game/game_room.h"
#include "strategium/game/game_manager.h"
#include "strategium/world/building.h"
#include "strategium/world/unit.h"
#include <thread>
#include <chrono>
#include <unordered_map>

namespace strategium {

GameRoom::GameRoom(int id, int max_players)
    : id_(id), max_players_(max_players) {}

void GameRoom::addPlayer(const Player& player) {
  std::lock_guard<std::mutex> lock(mutex_);
  state_.addPlayer(player);
}

void GameRoom::removePlayer(int player_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  Player* player = state_.getPlayer(player_id);
  if (player) {
    player->setStatus(PlayerStatus::Disconnected);
  }
}

void GameRoom::pushCommand(std::unique_ptr<Command> command) {
  std::lock_guard<std::mutex> lock(mutex_);
  command_queue_.push(std::move(command));
}

void GameRoom::start() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (is_running_.load(std::memory_order_acquire)) {
    return;
  }

  is_running_.store(true, std::memory_order_release);
  is_finished_.store(false, std::memory_order_release);

  if (state_.getWorld().getMap().getWidth() == 0) {
    state_.getWorld().initialize(32, 32);
  }

  if (!test_mode_.load(std::memory_order_relaxed)) {
    game_thread_ = std::thread(&GameRoom::gameLoop, this);
  }
}

void GameRoom::stop() {
  is_running_.store(false, std::memory_order_release);
  is_finished_.store(true, std::memory_order_release);

  if (game_thread_.joinable()) {
    game_thread_.join();
  }
}

void GameRoom::gameLoop() {
  using namespace std::chrono;
  using namespace std::this_thread;

  const auto tick_duration = microseconds(1000000 / tick_rate_);
  auto previous_time = steady_clock::now();
  auto accumulator = microseconds(0);

  while (is_running_.load(std::memory_order_acquire)) {
    auto current_time = steady_clock::now();
    auto frame_time = duration_cast<microseconds>(current_time - previous_time);
    previous_time = current_time;

    accumulator += frame_time;

    while (accumulator >= tick_duration) {
      tick();
      accumulator -= tick_duration;
    }

    yield();
  }
}

void GameRoom::tick() {
  if (!is_running_.load(std::memory_order_acquire)) {
    return;
  }

  DeltaState delta;
  bool has_state_callback = false;
  bool has_delta_callback = false;

  {
    std::lock_guard<std::mutex> lock(mutex_);

    has_state_callback = static_cast<bool>(state_callback_);
    has_delta_callback = static_cast<bool>(delta_callback_);

    if (enable_deltas_.load(std::memory_order_relaxed) && !first_tick_) {
      previous_state_ = state_;
    }

    int current_tick = state_.getTick();
    state_.setTick(current_tick + 1);

    processCommands();
    state_.getWorld().update(current_tick);
    state_.getWorld().updateResources(state_);
    checkVictoryCondition();

    if (enable_deltas_.load(std::memory_order_relaxed)) {
      if (!first_tick_) {
        delta = generateDeltaState(previous_state_, state_);
      } else {
        delta.is_full_snapshot = true;
        delta = generateDeltaState(GameState{}, state_);
        first_tick_ = false;
      }
    } else {
      delta.is_full_snapshot = true;
      first_tick_ = false;
    }
    delta.setTick(state_.getTick());
  }

  if (has_state_callback && state_callback_) {
    state_callback_(state_);
  }

  if (has_delta_callback && delta_callback_ && !delta.isEmpty()) {
    delta_callback_(delta);
  }
}

void GameRoom::processCommands() {
  while (!command_queue_.empty()) {
    auto command = std::move(command_queue_.front());
    command_queue_.pop();

    command->setGameState(&state_);
    if (command->validate()) {
      command->execute();
    }
  }
}

void GameRoom::checkVictoryCondition() {
  if (getPlayerCount() == 0) {
    is_finished_.store(true, std::memory_order_release);
    is_running_.store(false, std::memory_order_release);
    if (state_callback_) {
      state_callback_(state_);
    }
    return;
  }

  auto& world = state_.getWorld();
  auto& entities = world.getEntities();

  std::unordered_map<int, bool> player_has_main_hall;
  for (const auto& player : state_.getPlayers()) {
    player_has_main_hall[player.getId()] = false;
  }

  bool any_main_halls = false;
  for (const auto& entity : entities) {
    if (!entity->isAlive()) continue;

    auto* main_hall = dynamic_cast<const MainHall*>(entity.get());
    if (main_hall) {
      any_main_halls = true;
      int owner_id = entity->getOwnerId();
      if (owner_id >= 0) {
        player_has_main_hall[owner_id] = true;
      }
    }
  }

  if (!any_main_halls) {
    int active_count = state_.getActivePlayerCount();
    if (active_count <= 1 && getPlayerCount() > 1) {
      is_finished_.store(true, std::memory_order_release);
      is_running_.store(false, std::memory_order_release);
    }
    if (is_finished_.load(std::memory_order_acquire) && state_callback_) {
      state_callback_(state_);
    }
    return;
  }

  int players_with_hall = 0;
  int last_player_with_hall = -1;

  for (const auto& [player_id, has_hall] : player_has_main_hall) {
    if (has_hall) {
      players_with_hall++;
      last_player_with_hall = player_id;
    }
  }

  for (auto& player : state_.getPlayers()) {
    if (!player_has_main_hall[player.getId()]) {
      if (player.getStatus() == PlayerStatus::Active) {
        const_cast<Player&>(player).setStatus(PlayerStatus::Defeated);
      }
    }
  }

  int active_count = state_.getActivePlayerCount();

  if (players_with_hall == 0 && active_count == 0) {
    is_finished_.store(true, std::memory_order_release);
    is_running_.store(false, std::memory_order_release);
  } else if (players_with_hall == 1 && active_count > 1) {
    for (auto& player : state_.getPlayers()) {
      if (player.getId() != last_player_with_hall && player.getStatus() == PlayerStatus::Active) {
        const_cast<Player&>(player).setStatus(PlayerStatus::Defeated);
      }
    }
  }

  if (active_count <= 1 && getPlayerCount() > 1) {
    is_finished_.store(true, std::memory_order_release);
    is_running_.store(false, std::memory_order_release);
  }

  if (is_finished_.load(std::memory_order_acquire) && state_callback_) {
    state_callback_(state_);
  }
}

DeltaState GameRoom::generateDeltaState(const GameState& previous_state, const GameState& current_state) {
  DeltaState delta;
  
  trackEntityChanges(delta, previous_state, current_state);
  trackPlayerChanges(delta, previous_state, current_state);
  trackCellChanges(delta, previous_state, current_state);
  
  return delta;
}

void GameRoom::trackEntityChanges(DeltaState& delta, const GameState& previous_state, const GameState& current_state) {
  const auto& prev_entities = previous_state.getWorld().getEntities();
  const auto& curr_entities = current_state.getWorld().getEntities();

  std::unordered_map<uint64_t, std::shared_ptr<Entity>> prev_map;
  for (const auto& entity : prev_entities) {
    prev_map[entity->getId()] = entity;
  }
  
  std::unordered_map<uint64_t, std::shared_ptr<Entity>> curr_map;
  for (const auto& entity : curr_entities) {
    curr_map[entity->getId()] = entity;
  }

  for (const auto& [id, entity] : prev_map) {
    if (curr_map.find(id) == curr_map.end()) {
      EntityDelta entity_delta;
      entity_delta.id = id;
      entity_delta.delta_type = EntityDeltaType::Removed;
      delta.addEntityDelta(entity_delta);
      delta.entities_removed++;
    }
  }

  for (const auto& [id, entity] : curr_map) {
    auto it = prev_map.find(id);
    if (it == prev_map.end()) {
      EntityDelta entity_delta;
      entity_delta.id = id;
      entity_delta.delta_type = EntityDeltaType::Added;
      entity_delta.entity_type = static_cast<int>(entity->getType());
      entity_delta.owner_id = entity->getOwnerId();
      entity_delta.x = entity->getX();
      entity_delta.y = entity->getY();
      entity_delta.health = entity->getHealth();
      entity_delta.max_health = entity->getMaxHealth();

      const auto* unit = dynamic_cast<const Unit*>(entity.get());
      if (unit) {
        entity_delta.unit_type = static_cast<int>(unit->getUnitType());
        entity_delta.unit_state = static_cast<int>(unit->getState());
        entity_delta.speed = unit->getSpeed();
        entity_delta.current_command_id = unit->getCurrentCommandId();
      } else {
        entity_delta.unit_type = -1;
        entity_delta.unit_state = -1;
      }

      const auto* building = dynamic_cast<const Building*>(entity.get());
      if (building) {
        entity_delta.building_type = static_cast<int>(building->getBuildingType());
        entity_delta.width = building->getBuildWidth();
        entity_delta.height = building->getBuildHeight();
        entity_delta.complete = building->isComplete();
      } else {
        entity_delta.building_type = -1;
      }

      delta.addEntityDelta(entity_delta);
      delta.entities_added++;
    } else {
      const auto& prev_entity = it->second;
      bool position_changed = (entity->getX() != prev_entity->getX() || entity->getY() != prev_entity->getY());
      bool health_changed = (entity->getHealth() != prev_entity->getHealth());
      bool owner_changed = (entity->getOwnerId() != prev_entity->getOwnerId());
      bool state_changed = false;

      const auto* curr_unit = dynamic_cast<const Unit*>(entity.get());
      const auto* prev_unit = dynamic_cast<const Unit*>(prev_entity.get());
      if (curr_unit && prev_unit) {
        state_changed = (curr_unit->getState() != prev_unit->getState());
      }

      if (position_changed || health_changed || owner_changed || state_changed) {
        EntityDelta entity_delta;
        entity_delta.id = id;
        entity_delta.delta_type = EntityDeltaType::Modified;
        entity_delta.entity_type = static_cast<int>(entity->getType());
        entity_delta.owner_id = entity->getOwnerId();
        entity_delta.x = entity->getX();
        entity_delta.y = entity->getY();
        entity_delta.health = entity->getHealth();
        entity_delta.max_health = entity->getMaxHealth();
        entity_delta.position_changed = position_changed;
        entity_delta.health_changed = health_changed;
        entity_delta.owner_changed = owner_changed;
        entity_delta.state_changed = state_changed;
        
        if (curr_unit) {
          entity_delta.unit_type = static_cast<int>(curr_unit->getUnitType());
          entity_delta.unit_state = static_cast<int>(curr_unit->getState());
          entity_delta.speed = curr_unit->getSpeed();
          entity_delta.current_command_id = curr_unit->getCurrentCommandId();
        } else {
          entity_delta.unit_type = -1;
          entity_delta.unit_state = -1;
        }
        
        const auto* curr_building = dynamic_cast<const Building*>(entity.get());
        if (curr_building) {
          entity_delta.building_type = static_cast<int>(curr_building->getBuildingType());
          entity_delta.width = curr_building->getBuildWidth();
          entity_delta.height = curr_building->getBuildHeight();
          entity_delta.complete = curr_building->isComplete();
        } else {
          entity_delta.building_type = -1;
        }
        
        delta.addEntityDelta(entity_delta);
        delta.entities_modified++;
      }
    }
  }
}

void GameRoom::trackPlayerChanges(DeltaState& delta, const GameState& previous_state, const GameState& current_state) {
  const auto& curr_players = current_state.getPlayers();

  for (const auto& curr_player : curr_players) {
    const auto* prev_player = previous_state.getPlayer(curr_player.getId());

    PlayerDelta player_delta;
    player_delta.id = curr_player.getId();
    player_delta.status = static_cast<int>(curr_player.getStatus());
    player_delta.food = curr_player.getResources().food;
    player_delta.stone = curr_player.getResources().stone;

    bool resources_changed = false;
    bool status_changed = false;

    if (prev_player) {
      resources_changed = (curr_player.getResources().food != prev_player->getResources().food ||
                          curr_player.getResources().stone != prev_player->getResources().stone);
      status_changed = (curr_player.getStatus() != prev_player->getStatus());

      const auto& curr_ids = curr_player.getEntityIds();
      const auto& prev_ids = prev_player->getEntityIds();
      for (uint64_t id : curr_ids) {
        if (std::find(prev_ids.begin(), prev_ids.end(), id) == prev_ids.end()) {
          player_delta.added_entity_ids.push_back(id);
        }
      }

      for (uint64_t id : prev_ids) {
        if (std::find(curr_ids.begin(), curr_ids.end(), id) == curr_ids.end()) {
          player_delta.removed_entity_ids.push_back(id);
        }
      }
    } else {
      for (uint64_t id : curr_player.getEntityIds()) {
        player_delta.added_entity_ids.push_back(id);
      }
      resources_changed = true;
      status_changed = true;
    }
    
    player_delta.resources_changed = resources_changed;
    player_delta.status_changed = status_changed;
    
    if (resources_changed || status_changed || 
        !player_delta.added_entity_ids.empty() || !player_delta.removed_entity_ids.empty()) {
      delta.addPlayerDelta(player_delta);
      delta.players_modified++;
    }
  }
}

void GameRoom::trackCellChanges(DeltaState& delta, const GameState& previous_state, const GameState& current_state) {
  const auto& prev_map = previous_state.getWorld().getMap();
  const auto& curr_map = current_state.getWorld().getMap();

  int width = std::min(prev_map.getWidth(), curr_map.getWidth());
  int height = std::min(prev_map.getHeight(), curr_map.getHeight());

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const auto& prev_cell = prev_map.getCell(x, y);
      const auto& curr_cell = curr_map.getCell(x, y);

      bool type_changed = (static_cast<int>(curr_cell.getType()) != static_cast<int>(prev_cell.getType()));
      bool passable_changed = (curr_cell.isPassable() != prev_cell.isPassable());
      bool durability_changed = (curr_cell.getDurability() != prev_cell.getDurability());
      bool resource_changed = false;

      const auto* curr_resource = curr_cell.getResourceNode();
      const auto* prev_resource = prev_cell.getResourceNode();

      if ((curr_resource && !prev_resource) || (!curr_resource && prev_resource)) {
        resource_changed = true;
      } else if (curr_resource && prev_resource) {
        resource_changed = (curr_resource->amount != prev_resource->amount);
      }

      if (type_changed || passable_changed || durability_changed || resource_changed) {
        CellDelta cell_delta;
        cell_delta.x = x;
        cell_delta.y = y;
        cell_delta.type = static_cast<int>(curr_cell.getType());
        cell_delta.passable = curr_cell.isPassable();
        cell_delta.durability = curr_cell.getDurability();
        cell_delta.has_resource = (curr_resource != nullptr);
        if (curr_resource) {
          cell_delta.resource_type = static_cast<int>(curr_resource->type);
          cell_delta.resource_amount = curr_resource->amount;
        }
        cell_delta.visible = true;
        
        delta.addCellDelta(cell_delta);
        delta.cells_changed++;
      }
    }
  }
}

}  // namespace strategium
