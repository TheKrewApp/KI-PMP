#include "cleaner.hpp"
#include "game/game.hpp"
#include "log/log.hpp"

void Cleaner::cleanupPlayers() {
  if (!running.load()) {
    return;
  }

  std::vector<std::unique_ptr<Player>> toDelete;

  {
    std::lock_guard<std::mutex> lock(Game::players_mutex);
    Log::debugln("Cleaning up players...");
    auto &playerMap = Game::getPlayerMap();
    if (playerMap.empty()) {
      Log::debugln("No players to clean up.");
      return;
    }
    Log::debugf("Current player count: {}", playerMap.size());
    for (auto it = playerMap.begin(); it != playerMap.end();) {
      Player *player = it->second.get();
      if (!player) {
        Log::errorf("Player pointer is null for ID: {}", player->getId());
        continue;
      }

      player->decrementTTL();
      Log::debugf("Player {} TTL: {}", player->getId(), player->getTTL());

      if (!player->isAlive()) {
        Log::warnf("Player {} is not alive, deleting...", player->getId());
        Log::debugln("Marking player for deletion");
        toDelete.push_back(std::move(it->second));
        Log::debugln("Clean player data");
        if (player->getLobby()) {
          player->getLobby()->leave(player);
          player->setLobby(nullptr);
        }
        Log::debugln("Removing player from map");
        it = playerMap.erase(it);

      } else {
        ++it;
      }
    }
  }

  Log::debugf("Deleted {} players", toDelete.size());
  toDelete.clear();
}
