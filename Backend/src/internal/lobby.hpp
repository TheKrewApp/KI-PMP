#ifndef LOBBYCLASS_HPP
#define LOBBYCLASS_HPP

#include "message/response.hpp"
#include "player.hpp"

#include <algorithm>
#include <mutex>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

/* Player classes for N (4-8) players
 * 4 - L, T, A, A
 * 5 - L, T, A, A, G
 * 6 - L, T, A, A, A, G
 * 7 - L, T, A, A, A, G, G
 * 8 - L, T, T, A, A, A, G, G
 */

constexpr const char *PLAYER_CLASSES[9][8] = {
    {}, // 0 players
    {}, // 1 player
    {}, // 2 players
    {}, // 3 players
    {Player::LEADER, Player::TRAITOR, Player::ASSASSIN,
     Player::ASSASSIN}, // 4 players
    {Player::LEADER, Player::TRAITOR, Player::ASSASSIN, Player::ASSASSIN,
     Player::GUARDIAN}, // 5 players
    {Player::LEADER, Player::TRAITOR, Player::ASSASSIN, Player::ASSASSIN,
     Player::ASSASSIN, Player::GUARDIAN}, // 6 players
    {Player::LEADER, Player::TRAITOR, Player::ASSASSIN, Player::ASSASSIN,
     Player::ASSASSIN, Player::GUARDIAN, Player::GUARDIAN}, // 7 players
    {Player::LEADER, Player::TRAITOR, Player::TRAITOR, Player::ASSASSIN,
     Player::ASSASSIN, Player::ASSASSIN, Player::GUARDIAN,
     Player::GUARDIAN} // 8 players
};

class Lobby {
public:
  // Constructor
  Lobby();
  Lobby(const char *code);

  // Destructor
  ~Lobby() = default;

  // Member functions (Setters and Getters)
  // Setters
  void setCode(const char *code);

  // Getters
  const char *getCode() const;

  // Member functions (Player management)
  std::string join(Player *player);
  std::string leave(Player *player);

  // Game state handling
  std::string startGame(char *rarity);
  std::string endGame();

  bool isInGame() const {
    std::lock_guard<std::mutex> lock(lobby_mutex);
    return inGame;
  }

  const int getPlayerCount() const {
    std::lock_guard<std::mutex> lock(lobby_mutex);
    return static_cast<int>(players.size());
  }

  const bool markedForDeletion() const {
    std::lock_guard<std::mutex> lock(lobby_mutex);
    return shouldDelete;
  }

  // Lobby messaging
  void broadcastMessage(const std::string &message);
  std::vector<std::string> getPlayerList() const;

private:
  mutable std::mutex lobby_mutex;

  // Delete logic
  bool shouldDelete = false;

  char code[8];

  // Lobby settings
  int min = 4;
  int max = 8;

  // Shuffle players in the lobby for random assignment
  template <typename T> void shuffle(std::vector<T> &vec) {
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(vec.begin(), vec.end(), g);
  }

  // Lobby state
  bool inGame = false;
  std::unordered_map<std::string, Player *> players;

  // Deadlock prevention

  // Mark lobby for deletion
  void markForDeletion() { shouldDelete = true; }
};

#endif // !LOBBYCLASS_HPP
