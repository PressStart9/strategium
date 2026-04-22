#include "strategium/network/server.h"
#include "strategium/network/session.h"
#include "strategium/network/protocol.h"
#include <boost/bind.hpp>
#include <chrono>
#include <iostream>
#include <vector>

namespace strategium {

namespace {

constexpr int kBroadcastTickInterval = 1;

}  // namespace

Server::Server(boost::asio::io_context& io_context, short port)
    : socket_(io_context),
      acceptor_(io_context, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)),
      io_context_(io_context),
      port_(port) {}

void Server::start() {
  if (running_) {
    return;
  }
  running_ = true;
  std::cout << "Server started on port " << port_ << "\n";
  doAccept();
}

int Server::generatePlayerId() {
  std::lock_guard<std::mutex> lock(mutex_);
  int id = next_player_id_++;
  if (next_player_id_ < 0) {
    next_player_id_ = 1;
  }
  return id;
}

void Server::stop() {
  running_ = false;
  acceptor_.close();

  std::lock_guard<std::mutex> lock(mutex_);
  for (auto& [id, session] : sessions_) {
    session->stop();
  }
  sessions_.clear();
  room_sessions_.clear();
}

void Server::addSession(std::shared_ptr<Session> session) {
  std::lock_guard<std::mutex> lock(mutex_);
  int player_id = session->getPlayerId();
  if (player_id >= 0) {
    sessions_[player_id] = session;
    if (session->getRoomId() >= 0) {
      room_sessions_[session->getRoomId()].insert(player_id);
    }
  }
}

void Server::removeSession(int player_id) {
  int room_id = -1;
  bool room_still_has_players = false;

  std::lock_guard<std::mutex> lock(mutex_);

  auto it = sessions_.find(player_id);
  if (it != sessions_.end()) {
    room_id = it->second->getRoomId();
    sessions_.erase(it);

    if (room_id >= 0) {
      auto room_it = room_sessions_.find(room_id);
      if (room_it != room_sessions_.end()) {
        room_it->second.erase(player_id);
        if (room_it->second.empty()) {
          room_sessions_.erase(room_it);
          GameManager::instance().stopRoom(room_id);
        } else {
          room_still_has_players = true;
        }
      }
    }
  }

  if (room_still_has_players) {
    GameRoom* room = GameManager::instance().getRoom(room_id);
    if (room) {
      room->removePlayer(player_id);
      if (!room->isRunning() && room->getState().getActivePlayerCount() < 2) {
        cancelRoomStartCountdown(room_id);
        broadcastToRoom(Protocol::createResponse("start_countdown_cancelled", "not_enough_players"), room_id);
      }
    }
  }
}

Session* Server::getSession(int player_id) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = sessions_.find(player_id);
  if (it != sessions_.end()) {
    return it->second.get();
  }
  return nullptr;
}

void Server::broadcastState(const GameState& state, int room_id) {
  using namespace std::chrono;
  const auto started_at = steady_clock::now();
  std::vector<std::shared_ptr<Session>> sessions_to_send;
  
  {
    std::lock_guard<std::mutex> lock(mutex_);

    auto room_it = room_sessions_.find(room_id);
    if (room_it == room_sessions_.end()) {
      return;
    }

    for (int player_id : room_it->second) {
      auto session_it = sessions_.find(player_id);
      if (session_it != sessions_.end()) {
        sessions_to_send.push_back(session_it->second);
      }
    }
  }

  for (auto& session : sessions_to_send) {
    session->sendGameState(state);
  }

  const auto elapsed_ms = duration_cast<milliseconds>(steady_clock::now() - started_at).count();
  if (elapsed_ms >= 15) {
    std::cout << "[server] broadcastState room=" << room_id
              << " recipients=" << sessions_to_send.size()
              << " tick=" << state.getTick()
              << " elapsed_ms=" << elapsed_ms << "\n";
  }
}

void Server::broadcastDelta(const DeltaState& delta,
                            const GameState& previous_state,
                            const GameState& current_state,
                            int room_id) {
  std::vector<std::shared_ptr<Session>> sessions_to_send;

  {
    std::lock_guard<std::mutex> lock(mutex_);

    auto room_it = room_sessions_.find(room_id);
    if (room_it == room_sessions_.end()) {
      return;
    }

    for (int player_id : room_it->second) {
      auto session_it = sessions_.find(player_id);
      if (session_it != sessions_.end()) {
        sessions_to_send.push_back(session_it->second);
      }
    }
  }

  for (auto& session : sessions_to_send) {
    session->sendDeltaState(delta, previous_state, current_state);
  }
}

void Server::broadcastToRoom(const std::string& data, int room_id) {
  std::vector<std::shared_ptr<Session>> sessions_to_send;
  
  {
    std::lock_guard<std::mutex> lock(mutex_);

    auto room_it = room_sessions_.find(room_id);
    if (room_it == room_sessions_.end()) {
      return;
    }

    for (int player_id : room_it->second) {
      auto session_it = sessions_.find(player_id);
      if (session_it != sessions_.end()) {
        sessions_to_send.push_back(session_it->second);
      }
    }
  }

  for (auto& session : sessions_to_send) {
    session->send(data);
  }
}

void Server::configureRoomCallbacks(int room_id) {
  GameRoom* room = GameManager::instance().getRoom(room_id);
  if (!room) {
    return;
  }

  {
    std::lock_guard<std::mutex> lock(mutex_);
    finished_room_notifications_.erase(room_id);
  }

  room->setEnableDeltas(true);
  room->setStateCallback([this, room_id](const GameState& state) {
    GameRoom* current_room = GameManager::instance().getRoom(room_id);
    if (!current_room) {
      return;
    }

    if (current_room->isFinished()) {
      int winner_id = -1;
      for (const auto& player : state.getPlayers()) {
        if (player.getStatus() == PlayerStatus::Active) {
          winner_id = player.getId();
          break;
        }
      }

      bool should_notify = false;
      {
        std::lock_guard<std::mutex> lock(mutex_);
        should_notify = finished_room_notifications_.insert(room_id).second;
      }

      if (should_notify) {
        const std::string message = winner_id >= 0
            ? "winner_player_" + std::to_string(winner_id)
            : "match_finished";
        broadcastToRoom(Protocol::createResponse("game_finished", message), room_id);
      }
      return;
    }

    if (!current_room->isRunning()) {
      broadcastState(state, room_id);
      broadcastToRoom(Protocol::createResponse("waiting_for_players", "waiting_for_more_players"), room_id);
    }
  });
  room->setDeltaCallback([this, room_id](const DeltaState& delta,
                                         const GameState& previous_state,
                                         const GameState& current_state) {
    if (delta.getTick() % kBroadcastTickInterval == 0) {
      broadcastDelta(delta, previous_state, current_state, room_id);
    }
  });
}

bool Server::startRoomIfReady(int room_id) {
  GameRoom* room = GameManager::instance().getRoom(room_id);
  if (!room) {
    return false;
  }

  if (room->isRunning() || room->isFinished()) {
    return false;
  }

  if (room->getState().getActivePlayerCount() < 2) {
    return false;
  }

  configureRoomCallbacks(room_id);
  room->start();
  std::cout << "[server] room " << room_id << " started\n";
  broadcastState(room->getState(), room_id);
  broadcastToRoom(Protocol::createResponse("game_started", "match_started"), room_id);
  return true;
}

bool Server::requestRoomStart(int room_id, int requested_by_player_id) {
  GameRoom* room = GameManager::instance().getRoom(room_id);
  if (!room) {
    return false;
  }

  if (room->isRunning() || room->isFinished()) {
    return false;
  }

  if (room->getState().getActivePlayerCount() < 2) {
    return false;
  }

  std::shared_ptr<boost::asio::steady_timer> timer;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (room_start_timers_.find(room_id) != room_start_timers_.end()) {
      return false;
    }

    timer = std::make_shared<boost::asio::steady_timer>(io_context_, std::chrono::seconds(5));
    room_start_timers_[room_id] = timer;
  }

  broadcastToRoom(
      Protocol::createResponse(
          "start_countdown",
          "match_starting_in_5_seconds_by_player_" + std::to_string(requested_by_player_id)),
      room_id);
  std::cout << "[server] room " << room_id << " countdown started by player "
            << requested_by_player_id << "\n";

  timer->async_wait([this, room_id](const boost::system::error_code& ec) {
    if (ec) {
      return;
    }

    {
      std::lock_guard<std::mutex> lock(mutex_);
      room_start_timers_.erase(room_id);
    }

    startRoomIfReady(room_id);
  });

  return true;
}

void Server::cancelRoomStartCountdown(int room_id) {
  std::shared_ptr<boost::asio::steady_timer> timer;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = room_start_timers_.find(room_id);
    if (it == room_start_timers_.end()) {
      return;
    }
    timer = it->second;
    room_start_timers_.erase(it);
  }

  if (timer) {
    boost::system::error_code ec;
    timer->cancel(ec);
    std::cout << "[server] room " << room_id << " countdown cancelled\n";
  }
}

void Server::doAccept() {
  if (!running_) {
    return;
  }

  acceptor_.async_accept(
      socket_,
      [this](boost::system::error_code ec) {
        if (!ec) {
          auto session = std::make_shared<Session>(std::move(socket_), *this);
          session->start();
        } else {
          if (running_) {
            std::cerr << "Accept error: " << ec.message() << "\n";
          }
        }
        
        if (running_) {
          doAccept();
        }
      });
}

}  // namespace strategium
