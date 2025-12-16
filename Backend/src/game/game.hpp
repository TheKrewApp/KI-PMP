#ifndef GAME_HPP
#define GAME_HPP

#include "internal/lobby.hpp"
#include "internal/player.hpp"
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class Game {
public:
  static std::mutex players_mutex;

  static auto getInstance() -> Game *;
  static void destroyInstance();

  static void createLobby(const std::string &code, Player *creator);
  static void joinLobby(const std::string &code, Player *player);
  static void leaveLobby(const std::string &code, Player *player);
  static void deleteMarkedLobbies();

  static void createPlayer(const std::string &id,
                           uWS::WebSocket<true, true, PerSocketData> *ws);
  static Player *getPlayer(const std::string &id);
  static void reconnectPlayer(const std::string &id,
                              uWS::WebSocket<true, true, PerSocketData> *ws);
  static void disconnectPlayer(const std::string &id);

  static std::vector<Player *> getPlayers() {
    auto inst = getInstance();
    std::vector<Player *> playerList;
    for (const auto &pair : inst->inactivePlayers) {
      if (pair.second) {
        playerList.push_back(pair.second.get());
      }
    }
    return playerList;
  }

  // Expose player map for cleaner direct access (optional)
  static std::unordered_map<std::string, std::unique_ptr<Player>> &
  getPlayerMap() {
    return getInstance()->inactivePlayers;
  }

private:
  Game() = default;
  ~Game() = default;
  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;
  Game(Game &&) = delete;
  Game &operator=(Game &&) = delete;

  std::unordered_map<std::string, std::unique_ptr<Lobby>> lobbies;
  std::unordered_map<std::string, std::unique_ptr<Player>> players;
  std::unordered_map<std::string, std::unique_ptr<Player>> inactivePlayers;
};

#endif // GAME_HPP
