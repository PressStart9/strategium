#include "strategium/network/delta_state.h"

namespace strategium {

bool ClientStateCache::hasEntity(uint64_t id) const {
  return known_entities_.find(id) != known_entities_.end();
}

void ClientStateCache::addEntity(uint64_t id) {
  known_entities_[id] = true;
}

void ClientStateCache::removeEntity(uint64_t id) {
  known_entities_.erase(id);
}

void ClientStateCache::updateEntity(uint64_t id) {
  // Entity already exists, just mark as known
  known_entities_[id] = true;
}

void ClientStateCache::clear() {
  known_entities_.clear();
  last_known_tick_ = 0;
}

}  // namespace strategium
