#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "log/log.hpp"
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

/*
 * Response structure
 * {
 * "type": "lobby" | "info" | "game"
 * "method": <-
 * 		(lobby) "create" | "join" | "leave"
 * 		(info) "info"
 * 		(game) "start" | "stop" | "unveil" | "lobby"
 * "message": "" || <string> // Optional error message
 * "body": {} || "method" != "error" : {
 * 			(lobby) "code": <string>
 * 			(info) "players": std::vector<Player>
 * 			(game)
 * 			 \start | "stop"
 * 			 - "code": <string>
 * 			 - "running": <boolean>
 * 			 -- single player actions --
 * 			 - "role": <string>
 * 			 - "card": <json> {
 *				"id": <int>,
 *				"name": <string>,
 *				"role": <string>,
 *				"rarity": <string>,
 *				"text": <string>,
 *				"url": <string>.
 *				"rulings": [<string>]
 * 			 }
 * 			 - "live":? <boolean> // To be decided
 * 			 \unveil
 * 			 - "player": <string>
 * 			 - "role": <string>
 * 			 \lobby
 * 			 - "code": <string>
 * 			 - "role": <string> | "none"
 * 			 }
 * }
 */

static const std::unordered_map<std::string, std::string> supportedTypes = {
    {"lobby", "lobby"}, {"info", "info"}, {"game", "game"}, {"pong", "pong"}};

static const std::unordered_map<std::string, std::string>
    supportedLobbyMethods = {
        // Lobby methods
        {"create", "create"},
        {"join", "join"},
        {"leave", "leave"},
};

static const std::unordered_map<std::string, std::string> supportedInfoMethods =
    {
        // Info methods
        {"info", "info"},
        {"state", "state"},
};

static const std::unordered_map<std::string, std::string> supportedGameMethods =
    {
        // Game methods
        {"start", "start"},
        {"stop", "stop"},
        {"unveil", "unveil"},
        {"lobby", "lobby"},
};

class Response {
public:
  Response() {
    this->data = nlohmann::json::object();
    this->data["type"] = "";
    this->data["method"] = "";
    this->data["message"] = "";
    this->data["body"] = nlohmann::json::object();
  }

  std::string toString() const { return data.dump(); }

  void setType(const std::string &type) {
    if (supportedTypes.find(type) == supportedTypes.end()) {
      Log::errorf("Unsupported response type: {}", type);
      exit(1);
    }
    this->data["type"] = supportedTypes.at(type);
    Log::debugf("Response type set to: {}", this->data["type"].dump());
  }

  void setMethod(const std::string &method) {
    if (this->data["type"] == supportedTypes.at("lobby")) {
      if (supportedLobbyMethods.find(method) == supportedLobbyMethods.end()) {
        Log::errorf("Unsupported lobby method: {}", method);
        exit(1);
      } else {
        this->data["method"] = supportedLobbyMethods.at(method);
      }
    } else if (this->data["type"] == supportedTypes.at("info")) {
      if (supportedInfoMethods.find(method) == supportedInfoMethods.end()) {
        Log::errorf("Unsupported info method: {}", method);
        exit(1);
      } else {
        this->data["method"] = supportedInfoMethods.at(method);
      }
    } else if (this->data["type"] == supportedTypes.at("game")) {
      if (supportedGameMethods.find(method) == supportedGameMethods.end()) {
        Log::errorf("Unsupported game method: {}", method);
        exit(1);
      } else {
        this->data["method"] = supportedGameMethods.at(method);
      }
    } else if (this->data["type"] == supportedTypes.at("pong")) {
      if (method != "heartbeat") {
        Log::errorf("Unsupported pong method: {}", method);
        exit(1);
      } else {
        this->data["method"] = "heartbeat";
      }
    } else {
      Log::errorf("Type must be set before setting method");
      exit(1);
    }
  }

  template <typename... Args>
  void setMessage(const std::string_view &format, Args &&...args) {
    this->setMessagePrivate(
        std::vformat(format, std::make_format_args(args...)));
  }

  void setBody(const nlohmann::json &body) { this->data["body"] = body; }

private:
  void setMessagePrivate(const std::string &message) {
    this->data["message"] = message;
  }

  // Internal data are in nlohmann::json because there will be std::string,
  // int in the body
  nlohmann::json data;
};

#endif // !RESPONSE_HPP
