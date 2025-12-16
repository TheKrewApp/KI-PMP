#ifndef COLD_CFG_HPP
#define COLD_CFG_HPP

#include "log/log.hpp"
#include "tilde.hpp"
#include <format>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <string_view>

// Cold config data
/*
 * SSL key file
 * SSL cert file
 * Port
 * Host
 * Log level
 * Clean interval (seconds)
 * Max idle time (seconds)
 */

// CFG - Cold Config
class CFG {
public:
  static CFG &getInstance() {
    static CFG instance;
    return instance;
  }

  template <typename T> static T getValue(const std::string &key) {
    auto &instance = getInstance();
    if (instance.data.contains(key)) {
      try {
        Log::debugf("Retrieving config key '{}'", key);
        return instance.data[key].get<T>();
      } catch (const nlohmann::json::type_error &e) {
        throw std::runtime_error("Type error for key '" + key +
                                 "': " + e.what());
      }
    }
    throw std::runtime_error("Key not found: " + key);
  }

private:
  CFG();
  ~CFG() = default;
  CFG(const CFG &) = delete;
  CFG &operator=(const CFG &) = delete;
  CFG(CFG &&) = delete;
  CFG &operator=(CFG &&) = delete;

  static CFG instance;

  // Path to the config file (HARD-CODED for simplicity)
  const std::string ConfigFile =
      expandTilde("~/.config/mtg_treachery/config.json");
  const std::string ConfigFolder = expandTilde("~/.config/mtg_treachery");

  nlohmann::json data;

  void createDefaultConfig();
  void loadConfig();
  bool isValidConfig(nlohmann::json &ctx);
};

#endif // !COLD_CFG_HPP
