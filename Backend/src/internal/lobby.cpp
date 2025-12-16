#include "lobby.hpp"
#include "config/cfg.hpp"
#include "database/database.hpp"
#include "game/game.hpp"
#include "log/log.hpp"
#include "message/message.hpp"
#include <sstream>
#include <vector>

/*
----------------------------------------------------------------------------
  Contrustors
----------------------------------------------------------------------------
*/

// Blank constructor
Lobby::Lobby() { this->setCode(""); }

// Constructor with code
Lobby::Lobby(const char *code) {
  strncpy(this->code, code, sizeof(this->code) - 1);
  this->code[sizeof(this->code) - 1] = '\0'; // Ensure null termination
}

/*
----------------------------------------------------------------------------
  Member functions (Setters) | Thread-safe
----------------------------------------------------------------------------
*/

// Setter for code
void Lobby::setCode(const char *code) {
  std::lock_guard<std::mutex> lock(lobby_mutex);
  strncpy(this->code, code, sizeof(this->code) - 1);
  this->code[sizeof(this->code) - 1] = '\0'; // Ensure null termination
}

/*
----------------------------------------------------------------------------
  Member functions (Getters) | Thread-safe
----------------------------------------------------------------------------
*/

// Getter for code
const char *Lobby::getCode() const {
  std::lock_guard<std::mutex> lock(lobby_mutex);
  return code;
}

/*
----------------------------------------------------------------------------
  Member functions (Player management) | Thread-safe
----------------------------------------------------------------------------
*/

// Join a player to the lobby
std::string Lobby::join(Player *player) {
  std::lock_guard<std::mutex> lock(Lobby::lobby_mutex);
  std::stringstream ss;

  if (players.size() >= max) {
    ss << "Lobby " << code << " is full";
    return ss.str();
  }

  if (!player) {
    ss << "Null player cannot join lobby " << code;
    return ss.str();
  }

  if (players[player->getId()]) {
    ss << "Player " << player->getId() << " is already in lobby " << code;
    return ss.str();
  }

  if (this->inGame) {
    ss << "Lobby " << code << " is in game, cannot join";
    return ss.str();
  }

  players[player->getId()] = player;
  return "";
}

// Leave a player from the lobby
std::string Lobby::leave(Player *player) {
  std::lock_guard<std::mutex> lock(Lobby::lobby_mutex);
  std::stringstream ss;

  Log::debugf("Player {} is leaving lobby {}", player ? player->getId() : "N/A",
              code);

  if (players.empty()) {
    ss << "Lobby " << code << " is empty, cannot leave";
    return ss.str();
  }

  if (!player) {
    ss << "Null player cannot leave lobby " << code;
    return ss.str();
  }

  if (!players[player->getId()]) {
    ss << "Player " << player->getId() << " is not in lobby " << code;
    return ss.str();
  }

  if (this->inGame) {
    ss << "Lobby " << code << " is in game, cannot leave";
    return ss.str();
  }

  players.erase(player->getId());

  if (players.empty()) {
    Log::debugf("Lobby {} is empty, deleting it", code);
    this->markForDeletion();
  }
  return "";
}

/*
----------------------------------------------------------------------------
  Game state handling | Thread-safe
----------------------------------------------------------------------------
*/

// function to handle game start
std::string Lobby::startGame(char *rarity) {
  std::lock_guard<std::mutex> lock(Lobby::lobby_mutex);
  std::stringstream ss;

  if (players.size() < 4) {
    Log::errorf("Not enough players to start the game in lobby {}", code);
    ss << "Not enough players to start the game";
    return ss.str();
  }
  if (players.size() > 8) {
    Log::errorf("Too many players to start the game in lobby {}", code);
    ss << "Too many players to start the game";
    return ss.str();
  }

  std::vector<Player *> playersVec;

  for (const auto &pair : players) {
    if (pair.second) {
      auto player = pair.second;
      if (player->isConnected()) {
        playersVec.push_back(pair.second);
      }
    }
  }

  if (playersVec.size() < 4) {
    Log::errorf("Not enough active players present in the lobby");
    ss << "Not enough active players present in the lobby";
    return ss.str();
  }

  // Shuffle players in the lobby for random assignment
  this->shuffle<Player *>(playersVec);

  // Pull all cards from the database based on the specified rarity
  if (!rarity) {
    Log::errorf("Rarity is null in lobby {}", code);
    ss << "Rarity is null";
    return ss.str();
  }

  if (*rarity != 'U' && *rarity != 'R' && *rarity != 'M' && *rarity != 'A') {
    Log::errorf("Invalid rarity specified in lobby {}: {}", code, *rarity);
    ss << "Invalid rarity specified";
    return ss.str();
  }

  auto db = Database::getInstance(CFG::getValue<std::string>("database"));
  if (!db) {
    Log::errorf("Database instance is null in lobby {}", code);
    ss << "Database instance is null";
    return ss.str();
  }

  nlohmann::json guardianCards;
  nlohmann::json traitorCards;
  nlohmann::json assassinCards;
  nlohmann::json leaderCards;

  if (*rarity == 'A') {
    guardianCards = db->getCardsByRole(Roles::GUARDIAN);
    traitorCards = db->getCardsByRole(Roles::TRAITOR);
    assassinCards = db->getCardsByRole(Roles::ASSASSIN);
    leaderCards = db->getCardsByRole(Roles::LEADER);
    Log::debugf("Guardian cards: {}", guardianCards.dump());
    Log::debugf("Traitor cards: {}", traitorCards.dump());
    Log::debugf("Assassin cards: {}", assassinCards.dump());
    Log::debugf("Leader cards: {}", leaderCards.dump());
  } else {
    auto castRarity = static_cast<Rarities>(*rarity);
    guardianCards = db->getCardsByRoleAndRarity(Roles::GUARDIAN, castRarity);
    traitorCards = db->getCardsByRoleAndRarity(Roles::TRAITOR, castRarity);
    assassinCards = db->getCardsByRoleAndRarity(Roles::ASSASSIN, castRarity);
    leaderCards = db->getCardsByRoleAndRarity(Roles::LEADER, castRarity);
    Log::debugf("Cards pulled from database with rarity {} in lobby {}",
                *rarity, code);

    Log::debugf("Guardian cards: {}", guardianCards.dump());
    Log::debugf("Traitor cards: {}", traitorCards.dump());
    Log::debugf("Assassin cards: {}", assassinCards.dump());
    Log::debugf("Leader cards: {}", leaderCards.dump());
  }

  // Create vectors to hold the cards unique pointers
  std::vector<std::unique_ptr<nlohmann::json>> guardianCardPtrs;
  std::vector<std::unique_ptr<nlohmann::json>> traitorCardPtrs;
  std::vector<std::unique_ptr<nlohmann::json>> assassinCardPtrs;
  std::vector<std::unique_ptr<nlohmann::json>> leaderCardPtrs;

  // Populate the vectors with unique pointers to the cards
  // Guardian cards
  for (auto &card : guardianCards) {
    guardianCardPtrs.push_back(std::make_unique<nlohmann::json>(card));
  }
  // Traitor cards
  for (auto &card : traitorCards) {
    traitorCardPtrs.push_back(std::make_unique<nlohmann::json>(card));
  }
  // Assassin cards
  for (auto &card : assassinCards) {
    assassinCardPtrs.push_back(std::make_unique<nlohmann::json>(card));
  }
  // Leader cards
  for (auto &card : leaderCards) {
    leaderCardPtrs.push_back(std::make_unique<nlohmann::json>(card));
  }

  // Check if we have enough cards to start the game
  this->shuffle<std::unique_ptr<nlohmann::json>>(guardianCardPtrs);
  this->shuffle<std::unique_ptr<nlohmann::json>>(traitorCardPtrs);
  this->shuffle<std::unique_ptr<nlohmann::json>>(assassinCardPtrs);
  this->shuffle<std::unique_ptr<nlohmann::json>>(leaderCardPtrs);

  if (guardianCards.empty() || traitorCards.empty() || assassinCards.empty() ||
      leaderCards.empty()) {
    Log::errorf("Not enough cards to start the game in lobby {}", code);
    ss << "Not enough cards to start the game";
    return ss.str();
  }

  for (size_t i = 0; i < playersVec.size(); ++i) {
    Log::debugf("Assigning role {} to player {}",
                PLAYER_CLASSES[playersVec.size()][i], playersVec[i]->getId());
    playersVec[i]->setRole(PLAYER_CLASSES[playersVec.size()][i]);

    auto res = Response();
    res.setType("game");
    res.setMethod("start");
    auto body = nlohmann::json::object();
    body["code"] = code;
    body["running"] = true;
    body["role"] = playersVec[i]->getRole();
    if (playersVec[i]->getRole() == Player::GUARDIAN) {
      body["card"] = *guardianCardPtrs.back();
      guardianCardPtrs.pop_back();
    } else if (playersVec[i]->getRole() == Player::TRAITOR) {
      body["card"] = *traitorCardPtrs.back();
      traitorCardPtrs.pop_back();
    } else if (playersVec[i]->getRole() == Player::ASSASSIN) {
      body["card"] = *assassinCardPtrs.back();
      assassinCardPtrs.pop_back();
    } else if (playersVec[i]->getRole() == Player::LEADER) {
      body["card"] = *leaderCardPtrs.back();
      leaderCardPtrs.pop_back();
    } else {
      Log::errorf("Invalid role assigned to player {} in lobby {}",
                  playersVec[i]->getId(), code);
      ss << "Invalid role assigned to player " << playersVec[i]->getId();
      return ss.str();
    }
    res.setBody(body);

    playersVec[i]->setCard(body["card"]);
    playersVec[i]->setUnveiled(false);

    playersVec[i]->sendMessage(res.toString());
  }

  inGame = true;
  return "";
}

// function to handle game end
std::string Lobby::endGame() {
  std::lock_guard<std::mutex> lock(Lobby::lobby_mutex);
  std::stringstream ss;

  if (!inGame) {
    Log::errorf("No game is currently running in lobby {}", code);
    ss << "No game is currently running";
    return ss.str();
  }

  for (const auto &pair : players) {
    if (pair.second) {
      auto player = pair.second;
      player->setRole(Player::NONE);
      auto res = Response();
      res.setType("game");
      res.setMethod("stop");
      auto body = nlohmann::json::object();
      body["code"] = code;
      body["running"] = false;
      body["role"] = Player::NONE;
      res.setBody(body);
      player->setCard(nlohmann::json::object());
      player->setUnveiled(false);
      pair.second->sendMessage(res.toString());
    }
  }
  inGame = false;
  return "";
}

/*
----------------------------------------------------------------------------
  Member functions (Messaging)
----------------------------------------------------------------------------
*/
// Broadcast a message to all players in the lobby (!! THREAD INSECURE !!)
void Lobby::broadcastMessage(const std::string &message) {
  std::lock_guard<std::mutex> lock(Lobby::lobby_mutex);
  for (const auto &pair : players) {
    if (pair.second) {
      pair.second->sendMessage(message);
    }
  }
}

// Return a JSON string of the player list in the lobby
std::vector<std::string> Lobby::getPlayerList() const {
  std::lock_guard<std::mutex> lock(Lobby::lobby_mutex);
  // message : [ {P1} , {P2} , .... , {Pn}  ]
  std::vector<std::string> p;
  for (const auto &pair : players) {
    if (pair.second) {
      p.push_back(pair.second->toString());
    }
  }
  return p;
}
