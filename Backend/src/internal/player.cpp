#include "player.hpp"
#include "config/cfg.hpp"
#include "lobby.hpp"
#include <mutex>

/*
----------------------------------------------------------------------------
  Contrustors
----------------------------------------------------------------------------
*/
// Blank constructor
Player::Player() {
  this->setId("");
  this->setWebSocket(nullptr);
  this->setRole(this->NONE);
  this->setLobby(nullptr);
  this->setCard(nlohmann::json::object());
  this->setUnveiled(false);
  Log::debugln("Player created with default constructor");
}

// Constructor with ID
Player::Player(const char *id) {
  this->setId(id);
  this->setWebSocket(nullptr);
  this->setRole(this->NONE);
  this->setLobby(nullptr);
  this->setCard(nlohmann::json::object());
  this->setUnveiled(false);
  Log::debugf("Player {} created", id);
}

// Constructor with ID and WebSocket
Player::Player(const char *id, uWS::WebSocket<true, true, PerSocketData> *ws) {
  this->setId(id);
  if (ws == nullptr) {
    this->setWebSocket(nullptr);
  } else {
    this->markConnected();
    this->setWebSocket(ws);
  }

  this->setRole(this->NONE);
  this->setLobby(nullptr);
  this->setCard(nlohmann::json::object());
  this->setUnveiled(false);
  Log::debugf("Player {} created with WebSocket", id);
}

/*
----------------------------------------------------------------------------
  Destructor
----------------------------------------------------------------------------
*/

Player::~Player() { Log::warnf("Player {} destroyed", id); }

/*
----------------------------------------------------------------------------
  Member functions (Setters) | Thread-safe
----------------------------------------------------------------------------
*/

// Setter for ID
void Player::setId(const char *id) {
  std::lock_guard<std::mutex> lock(mtx);
  strncpy(this->id, id, sizeof(this->id) - 1);
  this->id[sizeof(this->id) - 1] = '\0';
}

// Setter for WebSocket
void Player::setWebSocket(uWS::WebSocket<true, true, PerSocketData> *ws) {
  std::lock_guard<std::mutex> lock(mtx);
  this->ws = ws;
}

// Setter for Role
void Player::setRole(const char *role) {
  std::lock_guard<std::mutex> lock(mtx);
  this->role = role;
}

// Setter for Lobby
void Player::setLobby(Lobby *lobby) {
  std::lock_guard<std::mutex> lock(mtx);
  this->lobby = lobby;
}

// Setter for Card
void Player::setCard(const nlohmann::json &card) {
  std::lock_guard<std::mutex> lock(mtx);
  this->card = card;
}

// Setter for Unveiled state
void Player::setUnveiled(bool state) {
  std::lock_guard<std::mutex> lock(mtx);
  this->unveiled = state;
}

/*
----------------------------------------------------------------------------
  Member functions (Getters) | Thread-safe
----------------------------------------------------------------------------
*/

// Getter for ID
const char *Player::getId() const {
  std::lock_guard<std::mutex> lock(mtx);
  return this->id;
}

// Getter for Role
const char *Player::getRole() const {
  std::lock_guard<std::mutex> lock(mtx);
  return this->role;
}

// Getter for Lobby
Lobby *Player::getLobby() const {
  std::lock_guard<std::mutex> lock(mtx);
  return this->lobby;
}

// Getter for Card
nlohmann::json Player::getCard() const {
  std::lock_guard<std::mutex> lock(mtx);
  return this->card;
}

// Getter for Unveiled state
bool Player::isUnveiled() const {
  std::lock_guard<std::mutex> lock(mtx);
  return this->unveiled;
}

// Getter for WebSocket
uWS::WebSocket<true, true, PerSocketData> *Player::getWebSocket() const {
  std::lock_guard<std::mutex> lock(mtx);
  return this->ws;
}

// Getter for TTL
uint16_t Player::getTTL() const {
  std::lock_guard<std::mutex> lock(mtx);
  return TTL;
}

/*
----------------------------------------------------------------------------
  Member functions (other) | Thread-safe
----------------------------------------------------------------------------
*/

std::string Player::toString() const {
  std::lock_guard<std::mutex> lock(mtx);
  nlohmann::json j;
  j["name"] = this->id;
  j["role"] = this->unveiled ? this->role : "";
  return j.dump();
}

/*
----------------------------------------------------------------------------
  Member functions (Messaging and TTL management) | Thread-safe
----------------------------------------------------------------------------
*/

// Sends a message to the player via WebSocket
void Player::sendMessage(const std::string &message) {
  std::lock_guard<std::mutex> lock(mtx);
  if (ws) {
    ws->send(message, uWS::OpCode::TEXT);
  } else {
    Log::errorf("WebSocket for player {} is not set!", id);
  }
}

// Resets TTL to 3 minutes (180 seconds)
void Player::resetTTL() { TTL = uint16_t(CFG::getValue<int>("max_idle_time")); }

// Decrements TTL by 10 second if not connected
void Player::decrementTTL() {
  std::lock_guard<std::mutex> lock(mtx);
  if (!connected && TTL >= CFG::getValue<int>("clean_interval")) {
    TTL -= uint16_t(CFG::getValue<int>("clean_interval"));
  }
}

// Returns true if player is still alive (TTL > 0)
bool Player::isAlive() const {
  std::lock_guard<std::mutex> lock(mtx);
  return TTL > 0;
}

// Marks player as disconnected, TTL will start ticking down
void Player::markDisconnected() {
  std::lock_guard<std::mutex> lock(mtx);
  connected = false;
  resetTTL();
}

// Marks player as reconnected, TTL resets
void Player::markConnected() {
  std::lock_guard<std::mutex> lock(mtx);
  connected = true;
  resetTTL();
}

// Returns true if player is currently connected
bool Player::isConnected() const {
  std::lock_guard<std::mutex> lock(mtx);
  return connected;
}
