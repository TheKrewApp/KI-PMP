#ifndef PLAYERCLASS_HPP
#define PLAYERCLASS_HPP

#include "config/cfg.hpp"
#include "log/log.hpp"

#include <cstring>
#include <memory>
#include <mutex>
#include <uWebSockets/WebSocket.h>

struct PerSocketData {
  std::unique_ptr<std::string> id;
};

class Lobby; // Forward declaration

class Player {
public:
  // Static constants
  static constexpr const char *GUARDIAN = "G";
  static constexpr const char *ASSASSIN = "A";
  static constexpr const char *TRAITOR = "T";
  static constexpr const char *LEADER = "L";
  static constexpr const char *NONE = "N";

  // Constructors
  Player();
  Player(const char *id);
  Player(const char *id, uWS::WebSocket<true, true, PerSocketData> *ws);

  // Destructor
  ~Player();

  // Member functions (Setters and Getters)
  // Setters
  void setId(const char *id);
  void setWebSocket(uWS::WebSocket<true, true, PerSocketData> *ws);
  void setRole(const char *role);
  void setCard(const nlohmann::json &card);
  void setLobby(Lobby *lobby);
  void setUnveiled(bool state);

  // Getters
  const char *getId() const;
  const char *getRole() const;
  nlohmann::json getCard() const;
  bool isUnveiled() const;
  Lobby *getLobby() const;
  uWS::WebSocket<true, true, PerSocketData> *getWebSocket() const;
  uint16_t getTTL() const;

  // Member functions (Messaging and TTL management)
  // Sends a message to the player via WebSocket
  void sendMessage(const std::string &message);

  // Decrements TTL by 10 second if not connected
  void decrementTTL();

  // Returns true if player is still alive (TTL > 0)
  bool isAlive() const;

  // Marks player as disconnected, TTL will start ticking down
  void markDisconnected();

  // Marks player as reconnected, TTL resets
  void markConnected();

  // Returns true if player is currently connected
  bool isConnected() const;

  // Player to json string
  std::string toString() const;

private:
  // Player is used by multiple threads, so all member functions must be
  mutable std::mutex mtx;

  // Player ID
  char id[8];
  // Player role in the game (default: NONE)
  const char *role;
  // Player unveild state
  bool unveiled = false;

  // Pointer to the lobby the player is in (nullptr if not in a lobby)
  Lobby *lobby = nullptr;
  // Pointer to the player's WebSocket connection (nullptr if not connected ->
  // TTL decays)
  uWS::WebSocket<true, true, PerSocketData> *ws = nullptr;

  // Time to live in seconds (decreases when disconnected, resets on reconnect)
  uint16_t TTL = uint16_t(CFG::getValue<int>(
      "max_idle_time"));  // Time to live in seconds (3 minutes)
  bool connected = false; // Player is not connected by default (WS -> nullptr)

  // Card memory
  nlohmann::json card = nlohmann::json::object();

  // Resets TTL to 3 minutes (180 seconds)
  void resetTTL();
};

#endif // !PLAYERCLASS_HPP
