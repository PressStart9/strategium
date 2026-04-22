#include "strategium/network/session.h"
#include "strategium/network/server.h"
#include "strategium/network/protocol.h"
#include "strategium/game/game_manager.h"
#include "strategium/commands/move_command.h"
#include "strategium/commands/attack_command.h"
#include "strategium/commands/build_command.h"
#include "strategium/commands/produce_command.h"
#include "strategium/commands/cancel_command.h"
#include "strategium/commands/gather_command.h"
#include "strategium/commands/dig_command.h"

#include <boost/bind.hpp>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>

namespace strategium {

using namespace rapidjson;

namespace {

std::string normalizePlayerName(std::string value)
{
  value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  }), value.end());
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
    return static_cast<char>(std::tolower(ch));
  });
  return value;
}

}  // namespace

Session::Session(boost::asio::ip::tcp::socket socket, Server& server)
    : socket_(std::move(socket)), server_(server) {}

void Session::start() {
  doRead();
}

void Session::stop() {
  if (stopped_.exchange(true, std::memory_order_acq_rel)) {
    return;
  }

  boost::system::error_code ec;
  socket_.shutdown(boost::asio::ip::tcp::socket::shutdown_both, ec);
  socket_.close(ec);
}

void Session::send(const std::string& data) {
  auto self = shared_from_this();
  boost::asio::post(
      socket_.get_executor(),
      [this, self, payload = data + "\n"]() mutable {
        if (stopped_.load(std::memory_order_acquire)) {
          return;
        }

        const bool write_idle = write_queue_.empty();
        write_queue_.push_back(std::move(payload));

        if (write_idle && !write_in_progress_) {
          doWrite();
        }
      });
}

void Session::checkMessageSize(size_t additional_bytes) {
  if (read_buffer_.size() + additional_bytes > max_message_size) {
    sendError("Message size exceeds maximum allowed size");
    stop();
    server_.removeSession(player_id_);
  }
}

void Session::doRead() {
  auto self = shared_from_this();

  if (read_buffer_.size() > max_message_size) {
    sendError("Message too large");
    stop();
    return;
  }

  boost::asio::async_read_until(
      socket_,
      read_buffer_,
      "\n",
      [this, self](boost::system::error_code ec, std::size_t /*bytes_transferred*/) {
        if (!ec && !stopped_.load(std::memory_order_acquire)) {
          std::istream istream(&read_buffer_);
          std::string message;
          std::getline(istream, message);

          if (!message.empty() && message.back() == '\r') {
            message.pop_back();
          }

          if (!message.empty()) {
            handleMessage(message);
          }

          doRead();
        } else if (ec) {
          server_.removeSession(player_id_);
        }
      });
}

void Session::doWrite() {
  auto self = shared_from_this();

  if (write_queue_.empty()) {
    write_in_progress_ = false;
    return;
  }

  write_in_progress_ = true;

  boost::asio::async_write(
      socket_,
      boost::asio::buffer(write_queue_.front()),
      [this, self](boost::system::error_code ec, std::size_t /*length*/) {
        if (!ec && !stopped_.load(std::memory_order_acquire)) {
          write_queue_.pop_front();

          if (!write_queue_.empty()) {
            doWrite();
          } else {
            write_in_progress_ = false;
          }
        } else {
          stop();
          server_.removeSession(player_id_);
        }
      });
}

void Session::handleMessage(const std::string& data) {
  Document doc;
  doc.Parse(data.c_str());

  if (doc.HasParseError() || !doc.IsObject()) {
    sendError("Invalid JSON format");
    return;
  }

  if (!doc.HasMember("type") || !doc["type"].IsString()) {
    sendError("Missing message type");
    return;
  }

  std::string type = doc["type"].GetString();

  if (type == "register") {
    handleRegister(doc);
  } else if (type == "command") {
    handleCommand(doc);
  } else if (type == "start_game") {
    handleStartGame(doc);
  } else {
    sendError("Unknown message type: " + type);
  }
}

void Session::handleRegister(const Document& doc) {
  if (!doc.HasMember("name") || !doc["name"].IsString()) {
    sendError("Missing player name");
    return;
  }

  std::string name = doc["name"].GetString();
  if (name.empty()) {
    sendError("Player name cannot be empty");
    return;
  }
  int room_id = 1;

  if (doc.HasMember("room_id") && doc["room_id"].IsInt()) {
    room_id = doc["room_id"].GetInt();
  }

  if (room_id <= 0) {
    room_id = 1;
  }

  GameRoom* room = GameManager::instance().getRoom(room_id);
  if (room) {
    if (room->isRunning()) {
      sendError("Requested room is already in progress");
      return;
    }
    if (room->isFull()) {
      sendError("Requested room is full");
      return;
    }
  }

  room = GameManager::instance().getOrCreateRoom(room_id);
  if (!room) {
    sendError("Failed to create or join room");
    return;
  }

  room_id_ = room->getId();
  game_room_ = room;

  const std::string normalized_name = normalizePlayerName(name);
  Player* reconnecting_player = nullptr;
  for (const auto& existing_player : room->getState().getPlayers()) {
    if (normalizePlayerName(existing_player.getName()) != normalized_name) {
      continue;
    }

    if (existing_player.getStatus() == PlayerStatus::Disconnected) {
      reconnecting_player = room->getState().getPlayer(existing_player.getId());
      break;
    } else {
      sendError("Another player in this room already uses that name");
      return;
    }
  }

  if (reconnecting_player) {
    player_id_ = reconnecting_player->getId();
    reconnecting_player->setStatus(PlayerStatus::Active);
    std::cout << "[server] player '" << name << "' rejoined room " << room_id_
              << " as existing slot " << player_id_ << "\n";
  } else {
    player_id_ = server_.generatePlayerId();
    Player player(player_id_, name, 0xFFFFFF);
    room->addPlayer(player);
  }

  server_.addSession(shared_from_this());
  server_.configureRoomCallbacks(room_id_);

  Document response;
  response.SetObject();
  auto& allocator = response.GetAllocator();

  response.AddMember("type", "registered", allocator);
  response.AddMember("player_id", player_id_, allocator);
  response.AddMember("room_id", room_id_, allocator);
  response.AddMember("status", "success", allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  response.Accept(writer);
  send(buffer.GetString());
  sendRoomJoined(room_id_);

  if (room->isRunning()) {
    sendGameState(room->getState());
  } else {
    send(Protocol::createResponse("waiting_for_players", "waiting_for_more_players"));
  }
}

void Session::handleStartGame(const Document& /*doc*/) {
  if (!game_room_) {
    sendError("Not in a game room. Please register first.");
    return;
  }

  if (game_room_->isRunning()) {
    sendError("Game is already running.");
    return;
  }

  if (game_room_->getState().getActivePlayerCount() < 2) {
    sendError("Not enough players to start the game.");
    return;
  }

  if (!server_.requestRoomStart(room_id_, player_id_)) {
    sendError("Unable to start the room right now.");
  }
}

void Session::handleCommand(const Document& doc) {
  if (!game_room_) {
    sendError("Not in a game room. Please register first.");
    return;
  }

  if (!game_room_->isRunning()) {
    sendError("Game has not started yet.");
    return;
  }

  if (!doc.HasMember("command") || !doc["command"].IsString()) {
    sendError("Missing command type");
    return;
  }

  std::string command_type = doc["command"].GetString();
  auto command = parseCommand(command_type, doc);

  if (command) {
    command->setPlayerId(player_id_);
    game_room_->pushCommand(std::move(command));
    sendCommandAck();
  } else {
    sendError("Failed to parse command");
  }
}

std::unique_ptr<Command> Session::parseCommand(const std::string& type, const Document& doc) {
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

void Session::sendError(const std::string& message) {
  send(Protocol::createError(message));
}

void Session::sendCommandAck() {
  send(Protocol::createCommandAck());
}

void Session::sendGameState(const GameState& state) {
  std::string json = Protocol::serializeGameState(state, player_id_);
  send(json);
}

void Session::sendRoomJoined(int room_id) {
  Document response;
  response.SetObject();
  auto& allocator = response.GetAllocator();

  response.AddMember("type", "room_joined", allocator);
  response.AddMember("room_id", room_id, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  response.Accept(writer);

  send(buffer.GetString());
}

void Session::sendDeltaState(const DeltaState& delta) {
  if (stopped_.load(std::memory_order_acquire)) {
    return;
  }

  state_cache_.setLastKnownTick(delta.getTick());

  for (const auto& entity_delta : delta.getEntityDeltas()) {
    if (entity_delta.delta_type == EntityDeltaType::Added) {
      state_cache_.addEntity(entity_delta.id);
    } else if (entity_delta.delta_type == EntityDeltaType::Removed) {
      state_cache_.removeEntity(entity_delta.id);
    } else if (entity_delta.delta_type == EntityDeltaType::Modified) {
      state_cache_.updateEntity(entity_delta.id);
    }
  }

  std::string json = Protocol::serializeDeltaState(delta, player_id_);
  send(json);
}

}  // namespace strategium
