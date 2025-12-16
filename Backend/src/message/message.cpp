#include "message.hpp"
#include "game/game.hpp"
#include "log/log.hpp"
#include "message/request.hpp"
#include "message/response.hpp"
#include <string_view>

// Helpers function - trim from both ends
inline std::string trim(std::string &str, char trimChar) {
  str.erase(str.find_last_not_of(trimChar) + 1);
  str.erase(0, str.find_first_not_of(trimChar));
  return str;
}

/*
----------------------------------------------------------------------------
  Constructor | Destructor
----------------------------------------------------------------------------
*/

Message::Message(const std::string_view &raw) {
  auto rawStr = std::string(raw);

  // Remove leading and trailing whitespace
  rawStr = trim(rawStr, '\n');
  rawStr = trim(rawStr, '\t');
  rawStr = trim(rawStr, ' ');
  rawStr = trim(rawStr, '\r');

  Request *req = new Request(rawStr);
  this->context_ = req;
}

Message::~Message() {
  if (context_) {
    delete context_;
    context_ = nullptr;
  }
}

void Message::handleRequest(uWS::WebSocket<true, true, PerSocketData> *ws) {
  Game::deleteMarkedLobbies();

  if (!ws) {
    Log::errorln("WebSocket pointer is null!");
    return;
  }

  auto *psd = ws->getUserData();
  if (!psd || !psd->id) {
    Log::errorln("PerSocketData or Player pointer is null!");
    return;
  }

  if (!this->context_) {
    Log::errorln("Message context is null!");
    return;
  }

  if (!this->context_->isValid()) {
    Log::errorln("Invalid message context!");
    return;
  }

  Log::debugf("Handling code: {} for player ID: {}",
              this->context_->getBody()["code"].dump(), *psd->id);

  Log::l2debugf("Getting code from body");
  std::string code = this->context_->getBody()["code"];

  Log::l2debugf("Code obtained: {}", code);
  auto *player = Game::getPlayer(*psd->id);
  if (!player) {
    Log::errorf("Player not found with ID: {}", *psd->id);
    return;
  }

  Log::l2debugf("Checking method code");
  if (this->context_->getType() == supportedRequestTypes.at(0)) {
    Log::l2debugf("type [{}] has been selected.", this->context_->getType());
    auto methods = supportedRequestMethods.at(supportedRequestTypes.at(0));
    /*
    ----------------------------------------------------------------------------
    Lobby creation
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(0)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      Game::createLobby(code, Game::getPlayer(*psd->id));
      return;
    }
    /*
    ----------------------------------------------------------------------------
    Lobby joining
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(1)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      Game::joinLobby(code, Game::getPlayer(*psd->id));
      return;
    }
    /*
    ----------------------------------------------------------------------------
    Lobby leaving
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(2)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      Game::leaveLobby(code, Game::getPlayer(*psd->id));
      return;
    }
    Log::errorf("Unknown method received for lobby type: {}",
                this->context_->getMethod());
    return;
  }
  if (this->context_->getType() == supportedRequestTypes.at(1)) {
    auto methods = supportedRequestMethods.at(supportedRequestTypes.at(1));
    Log::l2debugf("type [{}] has been selected.", this->context_->getType());
    /*
    ----------------------------------------------------------------------------
    Lobby player info
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(0)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      auto *lobby = player->getLobby();
      auto res = Response();
      res.setType("info");
      res.setMethod("info");

      Log::l3debugf("Created response {}", res.toString());
      if (!lobby) {
        Log::errorln("Player is not in a lobby in INFO_LOBBY");
        res.setMessage("Player is not in a lobby");
        player->sendMessage(res.toString());
        return;
      }

      auto body = nlohmann::json::object();
      body["code"] = lobby->getCode();
      body["players"] = lobby->getPlayerList();
      res.setBody(body);
      lobby->broadcastMessage(res.toString());
      return;
    }
    /*
    ----------------------------------------------------------------------------
    Get all player info (Lobby, Lobby state, Role, Card, etc.)
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(1)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      Log::l2debugf("Getting player lobby");
      auto *lobby = player->getLobby();
      auto res = Response();
      res.setType("info");
      res.setMethod("state");

      auto body = nlohmann::json::object();
      Log::l2debugf("Getting lobby code");
      body["code"] = lobby ? lobby->getCode() : "";
      Log::l2debugf("Getting in-game state");
      body["running"] = lobby ? lobby->isInGame() : false;
      Log::l2debugf("Getting player role");
      body["role"] = player->getRole();
      Log::l2debugf("Getting player card");
      body["card"] = player->getCard();
      Log::l2debugf("Getting player list");
      body["unveiled"] = player->isUnveiled();
      Log::l2debugf("Player unveiled state obtained");

      if (lobby) {
        body["players"] = lobby->getPlayerList();
      } else {
        body["players"] = nlohmann::json::array();
      }

      Log::l2debugf("Player list obtained");
      res.setBody(body);

      Log::l3debugf("Sending response {}", res.toString());

      player->sendMessage(res.toString());
      return;
    }

    Log::errorf("Unknown method received for info type: {}",
                this->context_->getMethod());
    return;
  }
  if (this->context_->getType() == supportedRequestTypes[2]) {
    auto methods = supportedRequestMethods.at(supportedRequestTypes.at(2));
    Log::l2debugf("type [{}] has been selected.", this->context_->getType());
    /*
    ----------------------------------------------------------------------------
    Game starting
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(0)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());

      auto res = Response();
      res.setType("game");
      res.setMethod("start");

      // check for rarity in body
      if (!this->context_->getBody().contains("rarity")) {
        Log::errorln("Rarity not specified in START_GAME");
        res.setMessage("Rarity not specified");
        player->sendMessage(res.toString());
        return;
      }

      std::string rarity =
          this->context_->getBody()["rarity"].get<std::string>();

      if (rarity != "U" && rarity != "R" && rarity != "M" && rarity != "any") {
        Log::errorf("Invalid rarity specified in START_GAME: {}", rarity);
        res.setMessage("Invalid rarity specified");
        player->sendMessage(res.toString());
        return;
      }

      // parse rarity to char
      char rarityChar = rarity[0];
      if (rarity == "any") {
        rarityChar = 'A';
      }

      auto *player = Game::getPlayer(*psd->id);
      if (!player) {
        Log::errorln("Player not found in START_GAME");
        return;
      }
      auto *lobby = player->getLobby();
      if (!lobby) {
        Log::errorln("Player is not in a lobby in START_GAME");
        res.setMessage("Player is not in a lobby");
        player->sendMessage(res.toString());
        return;
      }

      auto msg = lobby->startGame(&rarityChar);
      if (!msg.empty()) {
        res.setMessage(msg);
        player->sendMessage(res.toString());
        Log::errorf("Error starting game: {}", msg);
      }

      return;
    }
    /*
    ----------------------------------------------------------------------------
    Game ending
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(1)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      auto res = Response();
      res.setType("game");
      res.setMethod("stop");

      auto *lobby = player->getLobby();
      if (!lobby) {
        Log::errorln("Player is not in a lobby in STOP_GAME");
        res.setMessage("Player is not in a lobby");
        player->sendMessage(res.toString());
        return;
      }

      if (!lobby->isInGame()) {
        Log::errorln("Lobby is not in game in STOP_GAME");
        res.setMessage("Lobby is not in game");
        player->sendMessage(res.toString());
        return;
      }

      auto msg = lobby->endGame();
      if (!msg.empty()) {
        res.setMessage(msg);
        player->sendMessage(res.toString());
        Log::errorf("Error ending game: {}", msg);
      }
      return;
    }
    /*
    ----------------------------------------------------------------------------
    In-game unveil action
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(2)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      auto res = Response();
      res.setType("game");
      res.setMethod("unveil");

      auto *lobby = player->getLobby();

      if (!lobby) {
        Log::errorln("Player is not in a lobby in UNVEIL");
        res.setMessage("Player is not in a lobby");
        player->sendMessage(res.toString());
        return;
      }

      if (!lobby->isInGame()) {
        Log::errorln("Lobby is not in game in UNVEIL");
        res.setMessage("Lobby is not in game");
        player->sendMessage(res.toString());
        return;
      }

      auto body = nlohmann::json::object();
      player->setUnveiled(true);

      body["player"] = player->toString();
      res.setBody(body);

      lobby->broadcastMessage(res.toString());

      return;
    }
    /*
    ----------------------------------------------------------------------------
    In-game back to lobby action
    ----------------------------------------------------------------------------
    */
    if (this->context_->getMethod() == methods.at(3)) {
      Log::l3debugf("method [{}] has been selected",
                    this->context_->getMethod());
      auto res = Response();
      res.setType("game");
      res.setMethod("lobby");

      auto *lobby = player->getLobby();
      if (!lobby) {
        Log::errorln("Player is not in a lobby in BACK_TO_LOBBY");
        res.setMessage("Player is not in a lobby");
        player->sendMessage(res.toString());
        return;
      }

      if (lobby->isInGame()) {
        auto msg = lobby->endGame();
        if (!msg.empty()) {
          res.setMessage(msg);
          player->sendMessage(res.toString());
          Log::errorf("Error ending game: {}", msg);
          return;
        }
      } else {
        Log::warnln("Lobby is not in game in BACK_TO_LOBBY");
        res.setMessage("Lobby is not in game");
        player->sendMessage(res.toString());
      }

      return;
    }
  }
  /*
   ----------------------------------------------------------------------------
       Heartbeat response
   ----------------------------------------------------------------------------
   */
  if (this->context_->getType() == supportedRequestTypes.at(3)) {
    Log::l3debugf("method [{}] has been selected", this->context_->getMethod());
    auto res = Response();
    res.setType("pong");
    res.setMethod("heartbeat");

    player->sendMessage(res.toString());
    return;
  }

  // If we reach here, something went wrong
  Log::errorf("Unknown code received: {} for command {}", code,
              this->context_->getMethod());
  return;
}
