#pragma once

#include <string>
#include <memory>
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>

namespace strategium {

class GameState;
class Player;
class Entity;
class Unit;
class Building;
class Map;
class Cell;
class Command;
class DeltaState;
class EntityDelta;
class PlayerDelta;
class CellDelta;
class FogDelta;
class ClientStateCache;

class Protocol {
public:
  // Full state serialization
  static std::string serializeGameState(const GameState& state, int player_id = -1);
  static std::string serializePlayer(const Player& player);
  static std::string serializeEntity(const Entity& entity);
  static std::string serializeUnit(const Unit& unit);
  static std::string serializeBuilding(const Building& building);
  static std::string serializeMap(const Map& map, int player_id = -1);
  static std::string serializeCell(const Cell& cell);

  // Delta state serialization
  static std::string serializeDeltaState(const DeltaState& delta, int player_id = -1);
  static std::string serializeDeltaState(const DeltaState& delta,
                                         const GameState& previous_state,
                                         const GameState& current_state,
                                         int player_id);
  static std::string serializeEntityDelta(const EntityDelta& delta);
  static std::string serializePlayerDelta(const PlayerDelta& delta);
  static std::string serializeCellDelta(const CellDelta& delta);
  static std::string serializeFogDelta(const FogDelta& delta);

  // Response helpers
  static std::string createResponse(const std::string& type, const std::string& message = "");
  static std::string createError(const std::string& message);
  static std::string createCommandAck();

  // Command serialization/parsing
  static std::string serializeCommand(const Command& command);
  static std::unique_ptr<Command> parseCommand(const std::string& json);
  static std::unique_ptr<Command> parseCommand(const rapidjson::Document& doc);

private:
  static void addPlayerToJson(rapidjson::Value& players, const Player& player, rapidjson::Document::AllocatorType& allocator);
  static void addEntityToJson(rapidjson::Value& entities, const Entity& entity, rapidjson::Document::AllocatorType& allocator);
  static void addMapToJson(rapidjson::Value& map_data, const Map& map, int player_id, rapidjson::Document::AllocatorType& allocator);
};

}  // namespace strategium
