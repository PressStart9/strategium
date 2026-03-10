#pragma once

#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include "strategium/game/game_room.h"

namespace strategium {

class GameManager {
public:
  static GameManager& instance();

  int createRoom(int max_players = 4);
  void removeRoom(int room_id);

  GameRoom* getRoom(int room_id);
  GameRoom* getOrCreateRoom(int room_id);

  int getAvailableRoomId() const;
  std::vector<int> getActiveRoomIds() const;

  void startRoom(int room_id);
  void stopRoom(int room_id);

  int getRoomCount() const;

private:
  GameManager() = default;
  ~GameManager() = default;
  GameManager(const GameManager&) = delete;
  GameManager& operator=(const GameManager&) = delete;

  int generateRoomId();

  mutable std::mutex mutex_;
  std::unordered_map<int, std::shared_ptr<GameRoom>> rooms_;
  std::atomic<int> next_room_id_{1};
};

}  // namespace strategium
