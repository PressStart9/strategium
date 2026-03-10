#include "strategium/network/session.h"
#include "strategium/network/server.h"
#include "strategium/game/game_manager.h"
#include <boost/bind.hpp>
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>
#include <sstream>

namespace strategium {

using namespace rapidjson;

Session::Session(boost::asio::ip::tcp::socket socket, Server& server)
    : socket_(std::move(socket)), server_(server) {}

void Session::start() {
  doRead();
}

void Session::stop() {
  if (stopped_) {
    return;
  }
  stopped_ = true;
  
  boost::system::error_code ec;
  socket_.shutdown(boost::asio::ip::tcp::socket::shutdown_both, ec);
  socket_.close(ec);
}

void Session::send(const std::string& data) {
  if (stopped_) {
    return;
  }
  doWrite(data);
}

void Session::doRead() {
  auto self = shared_from_this();
  socket_.async_read_some(
      boost::asio::buffer(read_buffer_, max_length),
      [this, self](boost::system::error_code ec, std::size_t length) {
        if (!ec && !stopped_) {
          handleMessage(std::string(read_buffer_, length));
          doRead();
        } else if (ec) {
          server_.removeSession(player_id_);
        }
      });
}

void Session::doWrite(const std::string& data) {
  auto self = shared_from_this();
  boost::asio::async_write(
      socket_, boost::asio::buffer(data),
      [this, self](boost::system::error_code /*ec*/, std::size_t /*length*/) {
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
  int room_id = 1;

  if (doc.HasMember("room_id") && doc["room_id"].IsInt()) {
    room_id = doc["room_id"].GetInt();
  }

  player_id_ = static_cast<int>(std::hash<std::string>{}(name) % 1000);
  room_id_ = room_id;

  GameRoom* room = GameManager::instance().getOrCreateRoom(room_id);
  if (!room) {
    sendError("Failed to create or join room");
    return;
  }

  room_id_ = room->getId();
  game_room_ = room;

  Player player(player_id_, name, 0xFFFFFF);
  room->addPlayer(player);

  server_.addSession(shared_from_this());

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

  if (room->getPlayerCount() >= 2 && !room->isRunning()) {
    room->setStateCallback([this, room_id](const GameState& state) {
      sendGameState(state);
    });
    room->start();
  }
}

void Session::handleCommand(const Document& doc) {
  if (!game_room_) {
    sendError("Not in a game room. Please register first.");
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
  Document response;
  response.SetObject();
  auto& allocator = response.GetAllocator();

  response.AddMember("type", "error", allocator);
  response.AddMember("message", rapidjson::Value(message.c_str(), allocator), allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  response.Accept(writer);

  send(buffer.GetString());
}

void Session::sendCommandAck() {
  Document response;
  response.SetObject();
  auto& allocator = response.GetAllocator();

  response.AddMember("type", "command_ack", allocator);
  response.AddMember("status", "accepted", allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  response.Accept(writer);

  send(buffer.GetString());
}

void Session::sendGameState(const GameState& state) {
  Document response;
  response.SetObject();
  auto& allocator = response.GetAllocator();

  response.AddMember("type", "game_state", allocator);
  response.AddMember("tick", state.getTick(), allocator);

  rapidjson::Value players(rapidjson::kArrayType);
  for (const auto& player : state.getPlayers()) {
    rapidjson::Value p(rapidjson::kObjectType);
    p.AddMember("id", player.getId(), allocator);
    p.AddMember("name", rapidjson::Value(player.getName().c_str(), allocator), allocator);
    p.AddMember("color", player.getColor(), allocator);
    p.AddMember("status", static_cast<int>(player.getStatus()), allocator);

    rapidjson::Value resources(rapidjson::kObjectType);
    resources.AddMember("food", player.getResources().food, allocator);
    resources.AddMember("stone", player.getResources().stone, allocator);
    p.AddMember("resources", resources, allocator);

    players.PushBack(p, allocator);
  }
  response.AddMember("players", players, allocator);

  StringBuffer buffer;
  Writer<StringBuffer> writer(buffer);
  response.Accept(writer);

  send(buffer.GetString());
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

}  // namespace strategium
