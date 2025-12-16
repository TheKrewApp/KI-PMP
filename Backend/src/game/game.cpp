#include "game.hpp"
#include "log/log.hpp"
#include "message/response.hpp"

std::mutex Game::players_mutex;

auto Game::getInstance() -> Game * {
  static Game instance;
  return &instance;
}

/*
----------------------------------------------------------------------------
  Lobby creation
----------------------------------------------------------------------------
*/

void Game::createLobby(const std::string &code, Player *creator) {
  auto res = Response();
  res.setType("lobby");
  res.setMethod("create");

  if (code.empty()) {
    Log::errorln("Cannot add a lobby with an empty code!");
    res.setMessage("Cannot create a lobby with an empty code");
    creator->sendMessage(res.toString());
    return;
  }
  auto inst = getInstance();
  if (inst->lobbies.find(code) != inst->lobbies.end()) {
    Log::errorf("Lobby already exists for code: {}", code);
    res.setMessage("Lobby already exists for code: {}", code);
    creator->sendMessage(res.toString());
    return;
  }
  inst->lobbies[code] = std::make_unique<Lobby>(code.c_str());

  creator->setLobby(inst->lobbies[code].get());
  std::string msg = inst->lobbies[code]->join(creator);
  if (!msg.empty()) {
    Log::errorf("Could not add creator to the lobby: {}", msg);
    res.setMessage("Could not add creator to the lobby: {}", msg);
    creator->sendMessage(res.toString());
    return;
  }

  auto body = nlohmann::json::object();
  body["code"] = code;

  res.setBody(body);

  Log::debugf("{}", res.toString());
  creator->sendMessage(res.toString());
}

/*
----------------------------------------------------------------------------
  Lobby joining
----------------------------------------------------------------------------
*/

void Game::joinLobby(const std::string &code, Player *player) {
  auto res = Response();
  res.setType("lobby");
  res.setMethod("join");

  if (code.empty()) {
    Log::errorln("Cannot join a lobby with an empty code!");
    res.setMessage("Cannot join a lobby with an empty code");
    player->sendMessage(res.toString());
    return;
  }
  auto inst = getInstance();
  if (inst->lobbies.find(code) == inst->lobbies.end()) {
    Log::errorf("Lobby does not exists for code: {}", code);
    res.setMessage("Lobby does not exists for code: {}", code);
    player->sendMessage(res.toString());
    return;
  }

  // Check if player is already in the lobby
  if (player->getLobby() && player->getLobby()->getCode()) {
    Log::errorln("Player is already in the lobby");
    res.setMessage("Player is already in the lobby");
    player->sendMessage(res.toString());
    return;
  }

  player->setLobby(inst->lobbies[code].get());
  std::string msg = inst->lobbies[code]->join(player);
  if (!msg.empty()) {
    Log::errorf("Could not add player to the lobby: {}", msg);
    res.setMessage("Could not add player to the lobby: {}", msg);
    player->sendMessage(res.toString());
    return;
  }

  auto resInfo = Response();
  resInfo.setType("info");
  resInfo.setMethod("info");
  auto body = nlohmann::json::object();

  body["code"] = code;
  body["players"] = inst->lobbies[code]->getPlayerList();

  resInfo.setBody(body);

  inst->lobbies[code]->broadcastMessage(resInfo.toString());
}

/*
----------------------------------------------------------------------------
  Lobby leaving
----------------------------------------------------------------------------
*/

void Game::leaveLobby(const std::string &code, Player *player) {
  auto res = Response();
  res.setType("lobby");
  res.setMethod("leave");

  if (code.empty()) {
    Log::errorln("Cannot leave a lobby with an empty code!");
    res.setMessage("Cannot leave a lobby with an empty code");
    player->sendMessage(res.toString());
    return;
  }
  auto inst = getInstance();
  if (inst->lobbies.find(code) == inst->lobbies.end()) {
    Log::errorf("Lobby does not exists for code: {}", code);
    res.setMessage("Lobby does not exists for code: {}", code);
    player->sendMessage(res.toString());
    return;
  }

  // Check if player is in the lobby
  if (!player || !player->getLobby() || player->getLobby()->getCode() != code) {
    Log::errorf("Player is not in the lobby with code: {}", code);
    res.setMessage("Player is not in the lobby with code: {}", code);
    player->sendMessage(res.toString());
    return;
  }

  player->setLobby(nullptr);
  std::string msg = inst->lobbies[code]->leave(player);
  if (!msg.empty()) {
    Log::errorf("Could not remove player from the lobby: {}", msg);
    res.setMessage("Could not remove player from the lobby: {}", msg);
    player->sendMessage(res.toString());
    return;
  }

  auto resInfo = Response();
  resInfo.setType("info");
  resInfo.setMethod("info");
  auto body = nlohmann::json::object();
  body["code"] = code;
  res.setBody(body);
  player->sendMessage(res.toString());

  body["players"] = inst->lobbies[code]->getPlayerList();
  resInfo.setBody(body);
  inst->lobbies[code]->broadcastMessage(resInfo.toString());
}

/*
----------------------------------------------------------------------------
  Lobby deletion
----------------------------------------------------------------------------
*/

void Game::deleteMarkedLobbies() {
  auto inst = getInstance();

  for (auto it = inst->lobbies.begin(); it != inst->lobbies.end();) {
    if (it->second->markedForDeletion()) {
      Log::debugf("Deleting lobby with code: {}", it->first.c_str());
      it = inst->lobbies.erase(it);
    } else {
      ++it;
    }
  }
}

/*
----------------------------------------------------------------------------
  Player creation
----------------------------------------------------------------------------
*/

void Game::createPlayer(const std::string &id,
                        uWS::WebSocket<true, true, PerSocketData> *ws) {
  std::lock_guard<std::mutex> lock(Game::players_mutex);
  if (id.empty()) {
    Log::errorln("Cannot create a player with an empty ID!");
    return;
  }
  auto inst = getInstance();
  auto it = inst->players.find(id);
  if (it != inst->players.end() && it->second) {
    Log::warnf("Player already exists with ID: {}", id);
    return;
  }

  auto itI = inst->inactivePlayers.find(id);
  if (itI != inst->inactivePlayers.end() && itI->second) {
    Log::warnf("Player exists in Inactive Players with ID: {}", id);
    return;
  }

  Log::debugf("Calling player constructor with ID and WS: {}, ptr", id);
  inst->players[id] = std::make_unique<Player>(id.c_str(), ws);

  Log::debugf("Player created with ID: {}", id);
}

/*
  ----------------------------------------------------------------------------
  Player retrieval
  ----------------------------------------------------------------------------
*/

Player *Game::getPlayer(const std::string &id) {
  std::lock_guard<std::mutex> lock(Game::players_mutex);
  Log::debugf("Retrieving player with ID: {}", id);
  if (id.empty()) {
    Log::errorln("Cannot get a player with an empty ID!");
    return nullptr;
  }
  auto inst = getInstance();
  auto it = inst->players.find(id);
  if (it == inst->players.end() || !it->second) {
    Log::errorf("Player with ID {} is not in Active players!", id);
    Log::debugf("Checking Inactive Players for ID: {}", id);
    it = inst->inactivePlayers.find(id);
    if (it == inst->inactivePlayers.end() || !it->second) {
      Log::errorf("Player with ID {} not found in Inactive players!", id);
      return nullptr;
    }
  }
  Log::debugf("Player with ID {} found", id);
  return it->second.get();
}

/*
  ----------------------------------------------------------------------------
  Player reconnection
  ----------------------------------------------------------------------------
*/

void Game::reconnectPlayer(const std::string &id,
                           uWS::WebSocket<true, true, PerSocketData> *ws) {
  std::lock_guard<std::mutex> lock(Game::players_mutex);
  if (id.empty() || !ws) {
    Log::errorln("Player or WebSocket is null!");
    return;
  }

  auto inst = getInstance();

  Log::debugf("Reconnecting player with ID: {}", id);
  Log::debugf("Size of inactive players: {}", inst->inactivePlayers.size());
  Log::debugf("Size of active players: {}", inst->players.size());

  // If player is not in inactive players, check active players
  if (inst->inactivePlayers.find(id) == inst->inactivePlayers.end()) {
    // Check if player is in active players
    auto itA = inst->players.find(id);
    if (!itA->second) {
      Log::errorf("Player with ID {} does not exist in Active Players!", id);
      return;
    }

    Log::debugf("Player with ID {} found in Active Players!", id);

    // Reassign WebSocket and mark connected
    auto playerA = itA->second.get();
    Log::debugf("Getting player pointer for ID: {}", id);

    playerA->setWebSocket(ws);

    Log::debugf("WebSocket reassigned for player ID: {}", id);

    playerA->markConnected();

    Log::infof("Player {} reconnected", id);

    Log::debugf("Size of inactive players: {}", inst->inactivePlayers.size());
    Log::debugf("Size of active players: {}", inst->players.size());
    return;
  }

  auto it = inst->inactivePlayers.find(id);
  if (!it->second) {
    Log::errorf("Player with ID {} does not exist in Inactive Players!", id);

    return;
  }
  auto player = it->second.get();
  player->setWebSocket(ws);
  player->markConnected();
  inst->players[id] = std::move(inst->inactivePlayers[id]);
  inst->inactivePlayers.erase(id);
}

/*
  ----------------------------------------------------------------------------
  Player disconnection
  ----------------------------------------------------------------------------
*/

void Game::disconnectPlayer(const std::string &id) {
  std::lock_guard<std::mutex> lock(Game::players_mutex);
  if (id.empty()) {
    Log::errorln("Cannot disconnect a player with an empty ID!");
    return;
  }
  auto inst = getInstance();

  auto it = inst->players.find(id);
  if (it == inst->players.end() || !it->second) {
    Log::errorf("Player with ID {} does not exist in Active Players!", id);
    return;
  }
  auto player = it->second.get();
  player->setWebSocket(nullptr);
  player->markDisconnected();
  inst->inactivePlayers[id] = std::move(inst->players[id]);
  inst->players.erase(id);
}
