#include "strategium/game/game_manager.h"

namespace strategium {

GameManager& GameManager::instance() {
  static GameManager instance;
  return instance;
}

int GameManager::createRoom(int max_players) {
  std::lock_guard<std::mutex> lock(mutex_);

  int room_id = generateRoomId();
  auto room = std::make_shared<GameRoom>(room_id, max_players);

  rooms_[room_id] = room;

  return room_id;
}

void GameManager::removeRoom(int room_id) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto it = rooms_.find(room_id);
  if (it != rooms_.end()) {
    it->second->stop();
    rooms_.erase(it);
  }
}

GameRoom* GameManager::getRoom(int room_id) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto it = rooms_.find(room_id);
  if (it != rooms_.end()) {
    return it->second.get();
  }
  return nullptr;
}

GameRoom* GameManager::getOrCreateRoom(int room_id) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto it = rooms_.find(room_id);
  if (it != rooms_.end()) {
    return it->second.get();
  }

  int new_id = room_id;
  if (new_id <= 0) {
    new_id = generateRoomId();
  }

  auto room = std::make_shared<GameRoom>(new_id, 4);
  rooms_[new_id] = room;

  return room.get();
}

int GameManager::getAvailableRoomId() const {
  std::lock_guard<std::mutex> lock(mutex_);

  for (const auto& [id, room] : rooms_) {
    if (!room->isFull() && !room->isRunning()) {
      return id;
    }
  }

  return 0;
}

std::vector<int> GameManager::getActiveRoomIds() const {
  std::lock_guard<std::mutex> lock(mutex_);

  std::vector<int> ids;
  for (const auto& [id, room] : rooms_) {
    if (room->isRunning()) {
      ids.push_back(id);
    }
  }
  return ids;
}

void GameManager::startRoom(int room_id) {
  GameRoom* room = getRoom(room_id);
  if (room && !room->isRunning()) {
    room->start();
  }
}

void GameManager::stopRoom(int room_id) {
  removeRoom(room_id);
}

int GameManager::getRoomCount() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return static_cast<int>(rooms_.size());
}

int GameManager::generateRoomId() {
  return next_room_id_.fetch_add(1, std::memory_order_relaxed);
}

}  // namespace strategium
