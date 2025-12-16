#ifndef REQUEST_HPP
#define REQUEST_HPP

#include "log/log.hpp"
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

/*
 * Request structure
 * {
 * "type": "lobby" | "info" | "game"
 * "method": <-
 * 		(lobby) "create" | "join" | "leave"
 * 		(info) "info"
 * 		(game) "start" | "stop" | "unveil" | "lobby"
 * "body": {
 * 	"code": <string>
 * 	(unveil) - "player": <string>
 * 		 - "role": <char>
 * 	(start) - "rarity": <string> "U" | "R" | "M" | "any"
 * }
 */

static const std::vector<std::string> supportedRequestTypes = {"lobby", "info",
                                                               "game", "ping"};

static const std::unordered_map<std::string, std::vector<std::string>>
    supportedRequestMethods = {
        // Lobby methods
        {"lobby", {"create", "join", "leave"}},
        // Info methods
        {"info", {"info", "state"}},
        // Game methods
        {"game", {"start", "stop", "unveil", "lobby"}},
        // Ping methods
        {"ping", {"heartbeat"}}};

class Request {
public:
  Request(std::string_view raw) {
    auto parsed = nlohmann::json::object();

    try {
      parsed = nlohmann::json::parse(raw);
    } catch (const nlohmann::json::parse_error &e) {
      Log::errorf("Error parsing request JSON: {}", e.what());
    }

    if (!isValidRequest(parsed)) {
      Log::errorln("Invalid request structure");
      this->data = nlohmann::json::object();
      this->data["type"] = "";
      this->data["method"] = "";
      this->data["body"] = nlohmann::json::object();
      return;
    }

    this->data = parsed;
  }

  ~Request() = default;

  std::string getType() const { return this->data["type"].get<std::string>(); }
  std::string getMethod() const {
    return this->data["method"].get<std::string>();
  }
  nlohmann::json getBody() const { return this->data["body"]; }

  bool isValid() const {
    return !(this->data["type"].get<std::string>().empty() ||
             this->data["method"].get<std::string>().empty());
  }

private:
  // Parsing validation
  bool isValidRequest(nlohmann::json obj) const {
    if (!obj.contains("type") || !obj["type"].is_string()) {
      Log::errorln("Request error: 'type' is missing or not a string");
      return false;
    }
    if (!obj.contains("method") || !obj["method"].is_string()) {
      Log::errorln("Request error: 'method' is missing or not a string");
      return false;
    }
    if (!obj.contains("body") || !obj["body"].is_object()) {
      Log::errorln("Request error: 'body' is missing or not an object");
      return false;
    }

    std::string type = obj["type"].get<std::string>();
    std::string method = obj["method"].get<std::string>();

    if (std::find(supportedRequestTypes.begin(), supportedRequestTypes.end(),
                  type) == supportedRequestTypes.end()) {
      Log::errorf("Unsupported request type: {}", type);
      return false;
    }

    if (supportedRequestMethods.find(type) == supportedRequestMethods.end()) {
      Log::errorf("No methods found for request type: {}", type);
      return false;
    }

    return true;
  }

  // Internal data are in nlohmann::json because there will be std::string,
  // int in the body
  nlohmann::json data;
};

#endif // !REQUEST_HPP
