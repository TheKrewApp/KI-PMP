#include "cfg.hpp"
#include "log/log.hpp"
#include <cstdlib>
#include <filesystem>

void CFG::loadConfig() {
  std::ifstream configFile(this->ConfigFile);
  if (!configFile.is_open()) {
    Log::errorf("Could not open config file at {}", this->ConfigFile);
    exit(1);
  }

  auto ctx = nlohmann::json::object();

  try {
    configFile >> ctx;
  } catch (const nlohmann::json::parse_error &e) {
    Log::errorf("Error parsing config file: {}", e.what());
    exit(1);
  }

  if (!isValidConfig(ctx)) {
    Log::errorln("Config file is invalid. Please fix the errors.");
    exit(1);
  }

  this->data = ctx;

  for (auto it = this->data.begin(); it != this->data.end(); ++it) {
    if (it.value().is_string()) {
      if (it.value().get<std::string>().starts_with("~")) {
        it.value() = expandTilde(it.value());
      }

      if (it.key() == "log_level") {
        auto val = it.value().get<std::string>();
        Level logLevel;
        if (val == "ERROR") {
          logLevel = Level::ERROR;
        } else if (val == "WARN") {
          logLevel = Level::WARN;
        } else if (val == "SILENT") {
          logLevel = Level::SILENT;
        } else if (val == "DEBUG") {
          logLevel = Level::DEBUG;
        } else {
          Log::errorf("Invalid log level in config file: {}", val);
          exit(1);
        }
        Log::getInstance()->setLogLevel(logLevel);
      }
    }
  }

  configFile.close();
}

bool CFG::isValidConfig(nlohmann::json &ctx) {
  if (!ctx.contains("ssl_key") || !ctx["ssl_key"].is_string()) {
    Log::errorln("Config error: 'ssl_key' is missing or not a string");
    return false;
  }
  if (!ctx.contains("ssl_cert") || !ctx["ssl_cert"].is_string()) {
    Log::errorln("Config error: 'ssl_cert' is missing or not a string");
    return false;
  }
  if (!ctx.contains("port") || !ctx["port"].is_number_integer()) {
    Log::errorln("Config error: 'port' is missing or not an integer");
    return false;
  }
  if (!ctx.contains("host") || !ctx["host"].is_string()) {
    Log::errorln("Config error: 'host' is missing or not a string");
    return false;
  }
  if (!ctx.contains("log_level") || !ctx["log_level"].is_string()) {
    Log::errorln("Config error: 'log_level' is missing or not a string");
    return false;
  }
  if (!ctx.contains("clean_interval") ||
      !ctx["clean_interval"].is_number_integer()) {
    Log::errorln("Config error: 'clean_interval' is missing or not an integer");
    return false;
  }
  if (!ctx.contains("max_idle_time") ||
      !ctx["max_idle_time"].is_number_integer()) {
    Log::errorln("Config error: 'max_idle_time' is missing or not an integer");
    return false;
  }

  if (ctx["port"].get<int>() <= 0 || ctx["port"].get<int>() > 65535) {
    Log::errorln("Config error: 'port' must be between 1 and 65535");
    return false;
  }

  if (ctx["log_level"].get<std::string>() != "ERROR" &&
      ctx["log_level"].get<std::string>() != "WARN" &&
      ctx["log_level"].get<std::string>() != "SILENT" &&
      ctx["log_level"].get<std::string>() != "DEBUG") {
    Log::errorln(
        "Config error: 'log_level' must be one of ERROR, WARN, SILENT, DEBUG");
    return false;
  }

  if (ctx["max_idle_time"].get<int>() <= 0) {
    Log::errorln("Config error: 'max_idle_time' must be greater than 0");
    return false;
  }

  if (ctx["clean_interval"].get<int>() <= 0) {
    Log::errorln("Config error: 'clean_interval' must be greater than 0");
    return false;
  }

  return true;
}

void CFG::createDefaultConfig() {
  this->data = nlohmann::json::object();
  this->data["ssl_key"] = "";
  this->data["ssl_cert"] = "";
  this->data["port"] = 3000;
  this->data["host"] = "0.0.0.0";
  this->data["log_level"] = "SILENT";
  this->data["clean_interval"] = 10;
  this->data["max_idle_time"] = 180;
  this->data["database"] = "";

  std::ofstream configFile(this->ConfigFile);
  if (configFile.is_open()) {
    configFile << this->data.dump(4); // Pretty print with 4 spaces
    configFile.close();
  } else {
    Log::errorf("Could not create default config file at {}", this->ConfigFile);
    exit(1);
  }
}

CFG::CFG() {
  std::string folder = this->ConfigFolder;

  if (!std::filesystem::exists(folder)) {
    std::filesystem::create_directories(folder.c_str());

    if (!std::filesystem::exists(folder.c_str())) {
      throw std::runtime_error("Couldn't create config folder at " + folder);
    }
  }

  if (!std::filesystem::exists(this->ConfigFile)) {
    createDefaultConfig();
    Log::errorf("New cold config file was created at '{}'. Please edit it with "
                "correct informations.",
                this->ConfigFile);
    exit(1);
  }

  loadConfig();
}
