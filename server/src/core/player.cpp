#include "strategium/core/player.h"

namespace strategium {

Player::Player(int id, const std::string& name, int color)
    : id_(id), name_(name), color_(color) {}

void Player::removeEntityId(uint64_t id) {
  for (auto it = entity_ids_.begin(); it != entity_ids_.end(); ++it) {
    if (*it == id) {
      entity_ids_.erase(it);
      break;
    }
  }
}

}  // namespace strategium
