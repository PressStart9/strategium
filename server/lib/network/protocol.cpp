#include "strategium/network/protocol.h"
#include "strategium/game/game_state.h"
#include "strategium/commands/commands.h"
#include "strategium/network/delta_state.h"
#include "strategium/world/unit.h"
#include "strategium/world/building.h"
#include <algorithm>
#include <sstream>
#include <unordered_set>

namespace strategium {

using namespace rapidjson;

namespace {

bool isEntityVisibleToPlayer(const Entity& entity, const GameState& state, int player_id) {
  if (player_id < 0) {
    return true;
  }

  if (entity.getOwnerId() == player_id) {
    return true;
  }

  const auto& map = state.getWorld().getMap();
  const auto* building = dynamic_cast<const Building*>(&entity);

  const int width = building ? building->getBuildWidth() : 1;
  const int height = building ? building->getBuildHeight() : 1;

  for (int dy = 0; dy < height; ++dy) {
    for (int dx = 0; dx < width; ++dx) {
      const int x = entity.getX() + dx;
      const int y = entity.getY() + dy;
      if (!map.isValidPosition(x, y)) {
        continue;
      }
      if (map.getCell(x, y).getVisibility(player_id) == FogVisibility::Visible) {
        return true;
      }
    }
  }

  return false;
}

const Entity* findEntityById(const GameState& state, uint64_t entity_id) {
  return state.getWorld().getEntity(entity_id);
}

void addEntityDeltaJson(rapidjson::Value& entity_deltas,
                        const EntityDelta& entity_delta,
                        EntityDeltaType effective_delta_type,
                        rapidjson::Document::AllocatorType& allocator) {
  using namespace rapidjson;

  Value e(kObjectType);
  e.AddMember("id", static_cast<uint64_t>(entity_delta.id), allocator);
  e.AddMember("delta_type", static_cast<int>(effective_delta_type), allocator);

  if (effective_delta_type == EntityDeltaType::Added ||
      effective_delta_type == EntityDeltaType::Modified) {
    e.AddMember("entity_type", entity_delta.entity_type, allocator);
    e.AddMember("owner_id", entity_delta.owner_id, allocator);
    e.AddMember("x", entity_delta.x, allocator);
    e.AddMember("y", entity_delta.y, allocator);
    e.AddMember("health", entity_delta.health, allocator);
    e.AddMember("max_health", entity_delta.max_health, allocator);

    if (entity_delta.unit_type >= 0) {
      e.AddMember("unit_type", entity_delta.unit_type, allocator);
      e.AddMember("unit_state", entity_delta.unit_state, allocator);
      e.AddMember("speed", entity_delta.speed, allocator);
      e.AddMember("current_command_id", entity_delta.current_command_id, allocator);
    }

    if (entity_delta.building_type >= 0) {
      e.AddMember("building_type", entity_delta.building_type, allocator);
      e.AddMember("width", entity_delta.width, allocator);
      e.AddMember("height", entity_delta.height, allocator);
      e.AddMember("complete", entity_delta.complete, allocator);
    }

    if (effective_delta_type == EntityDeltaType::Modified) {
      e.AddMember("position_changed", entity_delta.position_changed, allocator);
      e.AddMember("health_changed", entity_delta.health_changed, allocator);
      e.AddMember("state_changed", entity_delta.state_changed, allocator);
      e.AddMember("owner_changed", entity_delta.owner_changed, allocator);
    }
  }

  entity_deltas.PushBack(e, allocator);
}

void addVisibleCellDeltaJson(rapidjson::Value& cell_deltas,
                             int x,
                             int y,
                             const Cell& cell,
                             rapidjson::Document::AllocatorType& allocator) {
  using namespace rapidjson;

  Value c(kObjectType);
  c.AddMember("x", x, allocator);
  c.AddMember("y", y, allocator);
  c.AddMember("type", static_cast<int>(cell.getType()), allocator);
  c.AddMember("passable", cell.isPassable(), allocator);
  c.AddMember("durability", cell.getDurability(), allocator);
  c.AddMember("has_resource", cell.hasResource(), allocator);
  if (cell.hasResource()) {
    const auto* node = cell.getResourceNode();
    if (node) {
      c.AddMember("resource_type", static_cast<int>(node->type), allocator);
      c.AddMember("resource_amount", node->amount, allocator);
    }
  }
  c.AddMember("visible", true, allocator);
  cell_deltas.PushBack(c, allocator);
}

EntityDelta makeEntityDeltaFromEntity(const Entity& entity)
{
  EntityDelta entity_delta;
  entity_delta.id = entity.getId();
  entity_delta.entity_type = static_cast<int>(entity.getType());
  entity_delta.owner_id = entity.getOwnerId();
  entity_delta.x = entity.getX();
  entity_delta.y = entity.getY();
  entity_delta.health = entity.getHealth();
  entity_delta.max_health = entity.getMaxHealth();

  if (const auto* unit = dynamic_cast<const Unit*>(&entity)) {
    entity_delta.unit_type = static_cast<int>(unit->getUnitType());
    entity_delta.unit_state = static_cast<int>(unit->getState());
    entity_delta.speed = unit->getSpeed();
    entity_delta.current_command_id = unit->getCurrentCommandId();
  } else {
    entity_delta.unit_type = -1;
    entity_delta.unit_state = -1;
  }

  if (const auto* building = dynamic_cast<const Building*>(&entity)) {
    entity_delta.building_type = static_cast<int>(building->getBuildingType());
    entity_delta.width = building->getBuildWidth();
    entity_delta.height = building->getBuildHeight();
    entity_delta.complete = building->isComplete();
  } else {
    entity_delta.building_type = -1;
  }

  return entity_delta;
}

}  // namespace

std::string Protocol::serializeCommand(const Command& command) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("id", static_cast<uint64_t>(command.getId()), allocator);
  doc.AddMember("player_id", command.getPlayerId(), allocator);
  doc.AddMember("tick", command.getTick(), allocator);

  const auto* move_cmd = dynamic_cast<const MoveCommand*>(&command);
  if (move_cmd) {
    doc.AddMember("command", "move", allocator);
    doc.AddMember("unit_id", static_cast<uint64_t>(move_cmd->getUnitId()), allocator);
    doc.AddMember("x", move_cmd->getTargetX(), allocator);
    doc.AddMember("y", move_cmd->getTargetY(), allocator);
  } else if (const auto* attack_cmd = dynamic_cast<const AttackCommand*>(&command)) {
    doc.AddMember("command", "attack", allocator);
    doc.AddMember("attacker_id", static_cast<uint64_t>(attack_cmd->getAttackerId()), allocator);
    doc.AddMember("target_id", static_cast<uint64_t>(attack_cmd->getTargetId()), allocator);
  } else if (const auto* build_cmd = dynamic_cast<const BuildCommand*>(&command)) {
    doc.AddMember("command", "build", allocator);
    doc.AddMember("builder_id", static_cast<uint64_t>(build_cmd->getBuilderId()), allocator);
    doc.AddMember("building_type", static_cast<int>(build_cmd->getBuildingType()), allocator);
    doc.AddMember("x", build_cmd->getBuildX(), allocator);
    doc.AddMember("y", build_cmd->getBuildY(), allocator);
  } else if (const auto* produce_cmd = dynamic_cast<const ProduceCommand*>(&command)) {
    doc.AddMember("command", "produce", allocator);
    doc.AddMember("building_id", static_cast<uint64_t>(produce_cmd->getBuildingId()), allocator);
    doc.AddMember("unit_type", static_cast<int>(produce_cmd->getUnitType()), allocator);
  } else if (const auto* cancel_cmd = dynamic_cast<const CancelCommand*>(&command)) {
    doc.AddMember("command", "cancel", allocator);
    doc.AddMember("command_id", static_cast<uint64_t>(cancel_cmd->getCommandIdToCancel()), allocator);
  } else if (const auto* gather_cmd = dynamic_cast<const GatherCommand*>(&command)) {
    doc.AddMember("command", "gather", allocator);
    doc.AddMember("worker_id", static_cast<uint64_t>(gather_cmd->getWorkerId()), allocator);
    doc.AddMember("x", gather_cmd->getTargetX(), allocator);
    doc.AddMember("y", gather_cmd->getTargetY(), allocator);
  } else if (const auto* dig_cmd = dynamic_cast<const DigCommand*>(&command)) {
    doc.AddMember("command", "dig", allocator);
    doc.AddMember("worker_id", static_cast<uint64_t>(dig_cmd->getWorkerId()), allocator);
    doc.AddMember("x", dig_cmd->getTargetX(), allocator);
    doc.AddMember("y", dig_cmd->getTargetY(), allocator);
  }

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);
  return buffer.GetString();
}

std::string Protocol::serializeGameState(const GameState& state, int player_id) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("type", "game_state", allocator);
  doc.AddMember("tick", state.getTick(), allocator);

  Value players(kArrayType);
  for (const auto& player : state.getPlayers()) {
    Value p(kObjectType);
    p.AddMember("id", player.getId(), allocator);
    p.AddMember("name", Value(player.getName().c_str(), allocator), allocator);
    p.AddMember("color", player.getColor(), allocator);
    p.AddMember("status", static_cast<int>(player.getStatus()), allocator);

    Value resources(kObjectType);
    resources.AddMember("food", player.getResources().food, allocator);
    resources.AddMember("stone", player.getResources().stone, allocator);
    p.AddMember("resources", resources, allocator);

    players.PushBack(p, allocator);
  }
  doc.AddMember("players", players, allocator);

  const auto& world = state.getWorld();
  Value map_data(kObjectType);
  addMapToJson(map_data, world.getMap(), player_id, allocator);
  doc.AddMember("map", map_data, allocator);

  Value entities(kArrayType);
  for (const auto& entity : world.getEntities()) {
    if (entity && entity->isAlive()) {
      if (player_id < 0 || isEntityVisibleToPlayer(*entity, state, player_id)) {
        addEntityToJson(entities, *entity, allocator);
      }
    }
  }
  doc.AddMember("entities", entities, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializePlayer(const Player& player) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("id", player.getId(), allocator);
  doc.AddMember("name", Value(player.getName().c_str(), allocator), allocator);
  doc.AddMember("color", player.getColor(), allocator);
  doc.AddMember("status", static_cast<int>(player.getStatus()), allocator);

  Value resources(kObjectType);
  resources.AddMember("food", player.getResources().food, allocator);
  resources.AddMember("stone", player.getResources().stone, allocator);
  doc.AddMember("resources", resources, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeEntity(const Entity& entity) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("id", static_cast<uint64_t>(entity.getId()), allocator);
  doc.AddMember("type", static_cast<int>(entity.getType()), allocator);
  doc.AddMember("owner_id", entity.getOwnerId(), allocator);
  doc.AddMember("x", entity.getX(), allocator);
  doc.AddMember("y", entity.getY(), allocator);
  doc.AddMember("health", entity.getHealth(), allocator);
  doc.AddMember("max_health", entity.getMaxHealth(), allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeUnit(const Unit& unit) {
  std::string base = serializeEntity(unit);
  
  Document doc;
  doc.Parse(base.c_str());
  auto& allocator = doc.GetAllocator();

  doc.AddMember("unit_type", static_cast<int>(unit.getUnitType()), allocator);
  doc.AddMember("state", static_cast<int>(unit.getState()), allocator);
  doc.AddMember("speed", unit.getSpeed(), allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeBuilding(const Building& building) {
  std::string base = serializeEntity(building);
  
  Document doc;
  doc.Parse(base.c_str());
  auto& allocator = doc.GetAllocator();

  doc.AddMember("building_type", static_cast<int>(building.getBuildingType()), allocator);
  doc.AddMember("width", building.getBuildWidth(), allocator);
  doc.AddMember("height", building.getBuildHeight(), allocator);
  doc.AddMember("complete", building.isComplete(), allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeMap(const Map& map, int player_id) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("width", map.getWidth(), allocator);
  doc.AddMember("height", map.getHeight(), allocator);

  Value cells(kArrayType);
  for (int y = 0; y < map.getHeight(); ++y) {
    for (int x = 0; x < map.getWidth(); ++x) {
      const auto& cell = map.getCell(x, y);
      
      if (player_id >= 0) {
        auto visibility = cell.getVisibility(player_id);
        if (visibility == FogVisibility::Hidden) {
          Value cell_data(kObjectType);
          cell_data.AddMember("x", x, allocator);
          cell_data.AddMember("y", y, allocator);
          cell_data.AddMember("visible", false, allocator);
          cells.PushBack(cell_data, allocator);
          continue;
        }
      }
      
      Value cell_data(kObjectType);
      cell_data.AddMember("x", x, allocator);
      cell_data.AddMember("y", y, allocator);
      cell_data.AddMember("type", static_cast<int>(cell.getType()), allocator);
      cell_data.AddMember("passable", cell.isPassable(), allocator);
      
      if (cell.getType() == CellType::Wall || cell.getType() == CellType::Stone) {
        cell_data.AddMember("durability", cell.getDurability(), allocator);
      }
      
      if (cell.hasResource()) {
        const auto* node = cell.getResourceNode();
        if (node) {
          Value resource(kObjectType);
          resource.AddMember("type", static_cast<int>(node->type), allocator);
          resource.AddMember("amount", node->amount, allocator);
          cell_data.AddMember("resource", resource, allocator);
        }
      }
      
      cells.PushBack(cell_data, allocator);
    }
  }
  doc.AddMember("cells", cells, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeCell(const Cell& cell) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("type", static_cast<int>(cell.getType()), allocator);
  doc.AddMember("passable", cell.isPassable(), allocator);
  doc.AddMember("durability", cell.getDurability(), allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::createResponse(const std::string& type, const std::string& message) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("type", Value(type.c_str(), allocator), allocator);
  if (!message.empty()) {
    doc.AddMember("message", Value(message.c_str(), allocator), allocator);
  }

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::createError(const std::string& message) {
  return createResponse("error", message);
}

std::string Protocol::createCommandAck() {
  return createResponse("command_ack", "accepted");
}

std::unique_ptr<Command> Protocol::parseCommand(const rapidjson::Document& doc) {
  if (!doc.HasMember("command") || !doc["command"].IsString()) {
    return nullptr;
  }

  std::string type = doc["command"].GetString();
  std::unique_ptr<Command> command;

  if (type == "move") {
    auto move_cmd = std::make_unique<MoveCommand>();
    if (doc.HasMember("unit_id") && doc["unit_id"].IsUint64()) {
      move_cmd->setUnitId(doc["unit_id"].GetUint64());
    }
    if (doc.HasMember("x") && doc["x"].IsInt() && doc.HasMember("y") && doc["y"].IsInt()) {
      move_cmd->setTarget(doc["x"].GetInt(), doc["y"].GetInt());
    }
    move_cmd->setTag(CommandTag::Move);
    command = std::move(move_cmd);
  } else if (type == "attack") {
    auto attack_cmd = std::make_unique<AttackCommand>();
    if (doc.HasMember("attacker_id") && doc["attacker_id"].IsUint64()) {
      attack_cmd->setAttackerId(doc["attacker_id"].GetUint64());
    }
    if (doc.HasMember("target_id") && doc["target_id"].IsUint64()) {
      attack_cmd->setTargetId(doc["target_id"].GetUint64());
    }
    attack_cmd->setTag(CommandTag::Attack);
    command = std::move(attack_cmd);
  } else if (type == "build") {
    auto build_cmd = std::make_unique<BuildCommand>();
    if (doc.HasMember("builder_id") && doc["builder_id"].IsUint64()) {
      build_cmd->setBuilderId(doc["builder_id"].GetUint64());
    }
    if (doc.HasMember("building_type") && doc["building_type"].IsInt()) {
      build_cmd->setBuildingType(static_cast<BuildingType>(doc["building_type"].GetInt()));
    }
    if (doc.HasMember("x") && doc["x"].IsInt() && doc.HasMember("y") && doc["y"].IsInt()) {
      build_cmd->setBuildPosition(doc["x"].GetInt(), doc["y"].GetInt());
    }
    build_cmd->setTag(CommandTag::Build);
    command = std::move(build_cmd);
  } else if (type == "produce") {
    auto produce_cmd = std::make_unique<ProduceCommand>();
    if (doc.HasMember("building_id") && doc["building_id"].IsUint64()) {
      produce_cmd->setBuildingId(doc["building_id"].GetUint64());
    }
    if (doc.HasMember("unit_type") && doc["unit_type"].IsInt()) {
      produce_cmd->setUnitType(static_cast<UnitType>(doc["unit_type"].GetInt()));
    }
    produce_cmd->setTag(CommandTag::Produce);
    command = std::move(produce_cmd);
  } else if (type == "gather") {
    auto gather_cmd = std::make_unique<GatherCommand>();
    if (doc.HasMember("worker_id") && doc["worker_id"].IsUint64()) {
      gather_cmd->setWorkerId(doc["worker_id"].GetUint64());
    }
    if (doc.HasMember("x") && doc["x"].IsInt() && doc.HasMember("y") && doc["y"].IsInt()) {
      gather_cmd->setTarget(doc["x"].GetInt(), doc["y"].GetInt());
    }
    gather_cmd->setTag(CommandTag::Gather);
    command = std::move(gather_cmd);
  } else if (type == "dig") {
    auto dig_cmd = std::make_unique<DigCommand>();
    if (doc.HasMember("worker_id") && doc["worker_id"].IsUint64()) {
      dig_cmd->setWorkerId(doc["worker_id"].GetUint64());
    }
    if (doc.HasMember("x") && doc["x"].IsInt() && doc.HasMember("y") && doc["y"].IsInt()) {
      dig_cmd->setTarget(doc["x"].GetInt(), doc["y"].GetInt());
    }
    dig_cmd->setTag(CommandTag::Dig);
    command = std::move(dig_cmd);
  } else if (type == "cancel") {
    auto cancel_cmd = std::make_unique<CancelCommand>();
    if (doc.HasMember("command_id") && doc["command_id"].IsUint64()) {
      cancel_cmd->setCommandIdToCancel(doc["command_id"].GetUint64());
    }
    cancel_cmd->setTag(CommandTag::Cancel);
    command = std::move(cancel_cmd);
  }

  return command;
}

std::unique_ptr<Command> Protocol::parseCommand(const std::string& json) {
  Document doc;
  doc.Parse(json.c_str());

  if (doc.HasParseError() || !doc.IsObject()) {
    return nullptr;
  }

  return parseCommand(doc);
}

void Protocol::addPlayerToJson(rapidjson::Value& players, const Player& player, rapidjson::Document::AllocatorType& allocator) {
  Value p(kObjectType);
  p.AddMember("id", player.getId(), allocator);
  p.AddMember("name", Value(player.getName().c_str(), allocator), allocator);
  p.AddMember("color", player.getColor(), allocator);
  p.AddMember("status", static_cast<int>(player.getStatus()), allocator);

  Value resources(kObjectType);
  resources.AddMember("food", player.getResources().food, allocator);
  resources.AddMember("stone", player.getResources().stone, allocator);
  p.AddMember("resources", resources, allocator);

  players.PushBack(p, allocator);
}

void Protocol::addEntityToJson(rapidjson::Value& entities, const Entity& entity, rapidjson::Document::AllocatorType& allocator) {
  Value e(kObjectType);
  e.AddMember("id", static_cast<uint64_t>(entity.getId()), allocator);
  e.AddMember("type", static_cast<int>(entity.getType()), allocator);
  e.AddMember("owner_id", entity.getOwnerId(), allocator);
  e.AddMember("x", entity.getX(), allocator);
  e.AddMember("y", entity.getY(), allocator);
  e.AddMember("health", entity.getHealth(), allocator);
  e.AddMember("max_health", entity.getMaxHealth(), allocator);

  const auto* unit = dynamic_cast<const Unit*>(&entity);
  if (unit) {
    e.AddMember("unit_type", static_cast<int>(unit->getUnitType()), allocator);
    e.AddMember("state", static_cast<int>(unit->getState()), allocator);
  }

  const auto* building = dynamic_cast<const Building*>(&entity);
  if (building) {
    e.AddMember("building_type", static_cast<int>(building->getBuildingType()), allocator);
    e.AddMember("width", building->getBuildWidth(), allocator);
    e.AddMember("height", building->getBuildHeight(), allocator);
  }

  entities.PushBack(e, allocator);
}

void Protocol::addMapToJson(rapidjson::Value& map_data, const Map& map, int player_id, rapidjson::Document::AllocatorType& allocator) {
  map_data.AddMember("width", map.getWidth(), allocator);
  map_data.AddMember("height", map.getHeight(), allocator);

  Value cells(kArrayType);
  for (int y = 0; y < map.getHeight(); ++y) {
    for (int x = 0; x < map.getWidth(); ++x) {
      const auto& cell = map.getCell(x, y);
      
      if (player_id >= 0) {
        auto visibility = cell.getVisibility(player_id);
        if (visibility == FogVisibility::Hidden) {
          continue;
        }
      }
      
      Value cell_data(kObjectType);
      cell_data.AddMember("x", x, allocator);
      cell_data.AddMember("y", y, allocator);
      cell_data.AddMember("type", static_cast<int>(cell.getType()), allocator);
      cell_data.AddMember("passable", cell.isPassable(), allocator);

      if (cell.getType() == CellType::Wall || cell.getType() == CellType::Stone) {
        cell_data.AddMember("durability", cell.getDurability(), allocator);
      }

      if (cell.hasResource()) {
        const auto* node = cell.getResourceNode();
        if (node) {
          Value resource(kObjectType);
          resource.AddMember("type", static_cast<int>(node->type), allocator);
          resource.AddMember("amount", node->amount, allocator);
          cell_data.AddMember("resource", resource, allocator);
        }
      }

      cells.PushBack(cell_data, allocator);
    }
  }
  map_data.AddMember("cells", cells, allocator);
}

std::string Protocol::serializeDeltaState(const DeltaState& delta, int player_id) {
  (void)player_id;
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("type", "delta", allocator);
  doc.AddMember("tick", delta.getTick(), allocator);
  doc.AddMember("is_full_snapshot", delta.is_full_snapshot, allocator);

  Value entity_deltas(kArrayType);
  for (const auto& entity_delta : delta.getEntityDeltas()) {
    addEntityDeltaJson(entity_deltas, entity_delta, entity_delta.delta_type, allocator);
  }
  doc.AddMember("entity_deltas", entity_deltas, allocator);

  Value player_deltas(kArrayType);
  for (const auto& player_delta : delta.getPlayerDeltas()) {
    Value p(kObjectType);
    p.AddMember("id", player_delta.id, allocator);
    p.AddMember("status", player_delta.status, allocator);
    p.AddMember("resources_changed", player_delta.resources_changed, allocator);
    p.AddMember("status_changed", player_delta.status_changed, allocator);

    if (player_delta.resources_changed) {
      p.AddMember("food", player_delta.food, allocator);
      p.AddMember("stone", player_delta.stone, allocator);
    }

    Value added_ids(kArrayType);
    for (uint64_t id : player_delta.added_entity_ids) {
      added_ids.PushBack(static_cast<uint64_t>(id), allocator);
    }
    p.AddMember("added_entity_ids", added_ids, allocator);

    Value removed_ids(kArrayType);
    for (uint64_t id : player_delta.removed_entity_ids) {
      removed_ids.PushBack(static_cast<uint64_t>(id), allocator);
    }
    p.AddMember("removed_entity_ids", removed_ids, allocator);

    player_deltas.PushBack(p, allocator);
  }
  doc.AddMember("player_deltas", player_deltas, allocator);

  Value cell_deltas(kArrayType);
  for (const auto& cell_delta : delta.getCellDeltas()) {
    Value c(kObjectType);
    c.AddMember("x", cell_delta.x, allocator);
    c.AddMember("y", cell_delta.y, allocator);
    c.AddMember("type", cell_delta.type, allocator);
    c.AddMember("passable", cell_delta.passable, allocator);
    c.AddMember("durability", cell_delta.durability, allocator);
    c.AddMember("has_resource", cell_delta.has_resource, allocator);
    if (cell_delta.has_resource) {
      c.AddMember("resource_type", cell_delta.resource_type, allocator);
      c.AddMember("resource_amount", cell_delta.resource_amount, allocator);
    }
    c.AddMember("visible", cell_delta.visible, allocator);
    cell_deltas.PushBack(c, allocator);
  }
  doc.AddMember("cell_deltas", cell_deltas, allocator);

  Value fog_deltas(kArrayType);
  for (const auto& fog_delta : delta.getFogDeltas()) {
    Value f(kObjectType);
    f.AddMember("x", fog_delta.x, allocator);
    f.AddMember("y", fog_delta.y, allocator);
    f.AddMember("visibility", fog_delta.visibility, allocator);
    fog_deltas.PushBack(f, allocator);
  }
  doc.AddMember("fog_deltas", fog_deltas, allocator);

  Value summary(kObjectType);
  summary.AddMember("entities_added", delta.entities_added, allocator);
  summary.AddMember("entities_modified", delta.entities_modified, allocator);
  summary.AddMember("entities_removed", delta.entities_removed, allocator);
  summary.AddMember("players_modified", delta.players_modified, allocator);
  summary.AddMember("cells_changed", delta.cells_changed, allocator);
  summary.AddMember("fog_changes", delta.fog_changes, allocator);
  doc.AddMember("summary", summary, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);
  return buffer.GetString();
}

std::string Protocol::serializeDeltaState(const DeltaState& delta,
                                          const GameState& previous_state,
                                          const GameState& current_state,
                                          int player_id) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("type", "delta", allocator);
  doc.AddMember("tick", delta.getTick(), allocator);
  doc.AddMember("is_full_snapshot", false, allocator);

  Value entity_deltas(kArrayType);
  std::unordered_set<uint64_t> handled_entity_ids;
  int entities_added = 0;
  int entities_modified = 0;
  int entities_removed = 0;
  for (const auto& entity_delta : delta.getEntityDeltas()) {
    handled_entity_ids.insert(entity_delta.id);
    const Entity* previous_entity = findEntityById(previous_state, entity_delta.id);
    const Entity* current_entity = findEntityById(current_state, entity_delta.id);

    const bool was_visible = previous_entity && isEntityVisibleToPlayer(*previous_entity, previous_state, player_id);
    const bool is_visible = current_entity && isEntityVisibleToPlayer(*current_entity, current_state, player_id);

    if (entity_delta.delta_type == EntityDeltaType::Removed) {
      if (was_visible) {
        addEntityDeltaJson(entity_deltas, entity_delta, EntityDeltaType::Removed, allocator);
        ++entities_removed;
      }
      continue;
    }

    if (!was_visible && is_visible) {
      addEntityDeltaJson(entity_deltas, entity_delta, EntityDeltaType::Added, allocator);
      ++entities_added;
      continue;
    }

    if (was_visible && !is_visible) {
      addEntityDeltaJson(entity_deltas, entity_delta, EntityDeltaType::Removed, allocator);
      ++entities_removed;
      continue;
    }

    if (is_visible) {
      addEntityDeltaJson(entity_deltas, entity_delta, entity_delta.delta_type, allocator);
      if (entity_delta.delta_type == EntityDeltaType::Added) {
        ++entities_added;
      } else {
        ++entities_modified;
      }
    }
  }

  for (const auto& entity : current_state.getWorld().getEntities()) {
    if (!entity || !entity->isAlive()) {
      continue;
    }
    if (handled_entity_ids.find(entity->getId()) != handled_entity_ids.end()) {
      continue;
    }

    const Entity* previous_entity = findEntityById(previous_state, entity->getId());
    const bool was_visible = previous_entity && isEntityVisibleToPlayer(*previous_entity, previous_state, player_id);
    const bool is_visible = isEntityVisibleToPlayer(*entity, current_state, player_id);

    if (!was_visible && is_visible) {
      EntityDelta synthetic_delta = makeEntityDeltaFromEntity(*entity);
      addEntityDeltaJson(entity_deltas, synthetic_delta, EntityDeltaType::Added, allocator);
      ++entities_added;
      handled_entity_ids.insert(entity->getId());
    }
  }

  for (const auto& entity : previous_state.getWorld().getEntities()) {
    if (!entity) {
      continue;
    }
    if (handled_entity_ids.find(entity->getId()) != handled_entity_ids.end()) {
      continue;
    }

    const Entity* current_entity = findEntityById(current_state, entity->getId());
    const bool was_visible = isEntityVisibleToPlayer(*entity, previous_state, player_id);
    const bool is_visible = current_entity && isEntityVisibleToPlayer(*current_entity, current_state, player_id);

    if (was_visible && !is_visible) {
      EntityDelta synthetic_delta;
      synthetic_delta.id = entity->getId();
      addEntityDeltaJson(entity_deltas, synthetic_delta, EntityDeltaType::Removed, allocator);
      ++entities_removed;
    }
  }
  doc.AddMember("entity_deltas", entity_deltas, allocator);

  Value player_deltas(kArrayType);
  for (const auto& player_delta : delta.getPlayerDeltas()) {
    std::vector<uint64_t> visible_added_ids;
    std::vector<uint64_t> visible_removed_ids;

    for (uint64_t id : player_delta.added_entity_ids) {
      const Entity* current_entity = findEntityById(current_state, id);
      if (current_entity && isEntityVisibleToPlayer(*current_entity, current_state, player_id)) {
        visible_added_ids.push_back(id);
      }
    }

    for (uint64_t id : player_delta.removed_entity_ids) {
      const Entity* previous_entity = findEntityById(previous_state, id);
      if (previous_entity && isEntityVisibleToPlayer(*previous_entity, previous_state, player_id)) {
        visible_removed_ids.push_back(id);
      }
    }

    if (!player_delta.resources_changed &&
        !player_delta.status_changed &&
        visible_added_ids.empty() &&
        visible_removed_ids.empty()) {
      continue;
    }

    Value p(kObjectType);
    p.AddMember("id", player_delta.id, allocator);
    p.AddMember("status", player_delta.status, allocator);
    p.AddMember("resources_changed", player_delta.resources_changed, allocator);
    p.AddMember("status_changed", player_delta.status_changed, allocator);

    if (player_delta.resources_changed) {
      p.AddMember("food", player_delta.food, allocator);
      p.AddMember("stone", player_delta.stone, allocator);
    }

    Value added_ids(kArrayType);
    for (uint64_t id : visible_added_ids) {
      added_ids.PushBack(static_cast<uint64_t>(id), allocator);
    }
    p.AddMember("added_entity_ids", added_ids, allocator);

    Value removed_ids(kArrayType);
    for (uint64_t id : visible_removed_ids) {
      removed_ids.PushBack(static_cast<uint64_t>(id), allocator);
    }
    p.AddMember("removed_entity_ids", removed_ids, allocator);

    player_deltas.PushBack(p, allocator);
  }
  doc.AddMember("player_deltas", player_deltas, allocator);

  Value cell_deltas(kArrayType);
  Value fog_deltas(kArrayType);
  std::unordered_set<uint64_t> emitted_visible_cells;
  const auto& previous_map = previous_state.getWorld().getMap();
  const auto& current_map = current_state.getWorld().getMap();
  const int width = std::min(previous_map.getWidth(), current_map.getWidth());
  const int height = std::min(previous_map.getHeight(), current_map.getHeight());
  int cells_changed = 0;
  int fog_changes = 0;

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const FogVisibility previous_visibility =
          player_id < 0 ? FogVisibility::Visible : previous_map.getCell(x, y).getVisibility(player_id);
      const FogVisibility current_visibility =
          player_id < 0 ? FogVisibility::Visible : current_map.getCell(x, y).getVisibility(player_id);

      if (previous_visibility != current_visibility) {
        Value f(kObjectType);
        f.AddMember("x", x, allocator);
        f.AddMember("y", y, allocator);
        f.AddMember("visibility", static_cast<int>(current_visibility), allocator);
        fog_deltas.PushBack(f, allocator);
        ++fog_changes;
      }

      if (current_visibility == FogVisibility::Visible &&
          previous_visibility != FogVisibility::Visible) {
        addVisibleCellDeltaJson(cell_deltas, x, y, current_map.getCell(x, y), allocator);
        emitted_visible_cells.insert((static_cast<uint64_t>(y) << 32U) | static_cast<uint32_t>(x));
        ++cells_changed;
      }
    }
  }

  for (const auto& cell_delta : delta.getCellDeltas()) {
    if (player_id >= 0) {
      if (!current_map.isValidPosition(cell_delta.x, cell_delta.y)) {
        continue;
      }
      if (current_map.getCell(cell_delta.x, cell_delta.y).getVisibility(player_id) != FogVisibility::Visible) {
        continue;
      }
    }

    const uint64_t key =
        (static_cast<uint64_t>(cell_delta.y) << 32U) | static_cast<uint32_t>(cell_delta.x);
    if (emitted_visible_cells.find(key) != emitted_visible_cells.end()) {
      continue;
    }

    if (!current_map.isValidPosition(cell_delta.x, cell_delta.y)) {
      continue;
    }

    addVisibleCellDeltaJson(cell_deltas,
                            cell_delta.x,
                            cell_delta.y,
                            current_map.getCell(cell_delta.x, cell_delta.y),
                            allocator);
    ++cells_changed;
  }
  doc.AddMember("cell_deltas", cell_deltas, allocator);
  doc.AddMember("fog_deltas", fog_deltas, allocator);

  Value summary(kObjectType);
  summary.AddMember("entities_added", entities_added, allocator);
  summary.AddMember("entities_modified", entities_modified, allocator);
  summary.AddMember("entities_removed", entities_removed, allocator);
  summary.AddMember("players_modified", delta.players_modified, allocator);
  summary.AddMember("cells_changed", cells_changed, allocator);
  summary.AddMember("fog_changes", fog_changes, allocator);
  doc.AddMember("summary", summary, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeEntityDelta(const EntityDelta& delta) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("id", static_cast<uint64_t>(delta.id), allocator);
  doc.AddMember("delta_type", static_cast<int>(delta.delta_type), allocator);

  if (delta.delta_type != EntityDeltaType::Removed) {
    doc.AddMember("entity_type", delta.entity_type, allocator);
    doc.AddMember("owner_id", delta.owner_id, allocator);
    doc.AddMember("x", delta.x, allocator);
    doc.AddMember("y", delta.y, allocator);
    doc.AddMember("health", delta.health, allocator);
    doc.AddMember("max_health", delta.max_health, allocator);

    if (delta.unit_type >= 0) {
      doc.AddMember("unit_type", delta.unit_type, allocator);
      doc.AddMember("unit_state", delta.unit_state, allocator);
    }

    if (delta.building_type >= 0) {
      doc.AddMember("building_type", delta.building_type, allocator);
      doc.AddMember("width", delta.width, allocator);
      doc.AddMember("height", delta.height, allocator);
    }
  }

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializePlayerDelta(const PlayerDelta& delta) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("id", delta.id, allocator);
  doc.AddMember("status", delta.status, allocator);
  doc.AddMember("resources_changed", delta.resources_changed, allocator);
  doc.AddMember("status_changed", delta.status_changed, allocator);

  if (delta.resources_changed) {
    Value resources(kObjectType);
    resources.AddMember("food", delta.food, allocator);
    resources.AddMember("stone", delta.stone, allocator);
    doc.AddMember("resources", resources, allocator);
  }

  Value added_ids(kArrayType);
  for (uint64_t id : delta.added_entity_ids) {
    added_ids.PushBack(static_cast<uint64_t>(id), allocator);
  }
  doc.AddMember("added_entity_ids", added_ids, allocator);

  Value removed_ids(kArrayType);
  for (uint64_t id : delta.removed_entity_ids) {
    removed_ids.PushBack(static_cast<uint64_t>(id), allocator);
  }
  doc.AddMember("removed_entity_ids", removed_ids, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeCellDelta(const CellDelta& delta) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("x", delta.x, allocator);
  doc.AddMember("y", delta.y, allocator);
  doc.AddMember("type", delta.type, allocator);
  doc.AddMember("passable", delta.passable, allocator);
  doc.AddMember("durability", delta.durability, allocator);
  doc.AddMember("has_resource", delta.has_resource, allocator);
  doc.AddMember("visible", delta.visible, allocator);

  if (delta.has_resource) {
    Value resource(kObjectType);
    resource.AddMember("type", delta.resource_type, allocator);
    resource.AddMember("amount", delta.resource_amount, allocator);
    doc.AddMember("resource", resource, allocator);
  }

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

std::string Protocol::serializeFogDelta(const FogDelta& delta) {
  Document doc;
  doc.SetObject();
  auto& allocator = doc.GetAllocator();

  doc.AddMember("x", delta.x, allocator);
  doc.AddMember("y", delta.y, allocator);
  doc.AddMember("visibility", delta.visibility, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  doc.Accept(writer);

  return buffer.GetString();
}

}  // namespace strategium
