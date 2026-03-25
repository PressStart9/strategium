#include "strategium/network/server.h"
#include "strategium/network/session.h"
#include <boost/bind.hpp>
#include <iostream>
#include <vector>

namespace strategium {

Server::Server(boost::asio::io_context& io_context, short port)
    : socket_(io_context),
      acceptor_(io_context, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)),
      io_context_(io_context),
      port_(port) {
  doAccept();
}

void Server::start() {
  running_ = true;
  std::cout << "Server started on port " << port_ << "\n";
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
  }
}

void Server::removeSession(int player_id) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto it = sessions_.find(player_id);
  if (it != sessions_.end()) {
    int room_id = it->second->getRoomId();
    sessions_.erase(it);

    if (room_id >= 0) {
      auto room_it = room_sessions_.find(room_id);
      if (room_it != room_sessions_.end()) {
        room_it->second.erase(player_id);
        if (room_it->second.empty()) {
          room_sessions_.erase(room_it);
          GameManager::instance().stopRoom(room_id);
        }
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
