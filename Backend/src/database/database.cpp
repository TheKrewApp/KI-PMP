#include "database.hpp"
#include <cstdlib>
#include <filesystem>

/*
----------------------------------------------------------------------------
  Singleton instance getter
----------------------------------------------------------------------------
*/

auto Database::getInstance(std::string db_name) -> Database * {
  // Check if name is defined
  if (db_name.empty()) {
    Log::errorln("Database name cannot be empty");
    exit(1);
  }

  // Check if file exits
  if (!std::filesystem::exists(db_name)) {
    Log::errorf("Database file {} does not exist", db_name);
    Log::infof("Download latest database from "
               "https://github.com/The-Krew/MTG-Treachery-Database");
    exit(1);
  }

  // Create singleton instance
  static Database instance(db_name);
  return &instance;
}

auto Database::getInstance() -> Database * {
  static Database *instance = nullptr;
  if (!instance) {
    Log::errorln("Database instance is not initialized. Call "
                 "Database::getInstance(std::string db_name) first.");
    exit(1);
  }
  return instance;
}

/*
----------------------------------------------------------------------------
  Constructor
----------------------------------------------------------------------------
*/

Database::Database(std::string db_name) {
  int rc = sqlite3_open(db_name.c_str(), &db);

  // Check if database opened successfully
  if (rc) {
    Log::errorf("Can't open database: {}", sqlite3_errmsg(db));
    sqlite3_close(db);
    exit(1);
  }
}

/*
----------------------------------------------------------------------------
  Unfiltered card getters
----------------------------------------------------------------------------
*/

nlohmann::json Database::getGuardianCards() {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Guardian';";

  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  auto res = this->getCards(stmt);
  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }
  return res;
}

nlohmann::json Database::getTraitorCards() {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Traitor';";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  auto res = this->getCards(stmt);
  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }
  return res;
}

nlohmann::json Database::getAssassinCards() {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Assassin';";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  auto res = this->getCards(stmt);
  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }
  return res;
}

nlohmann::json Database::getLeaderCards() {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Leader';";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  auto res = this->getCards(stmt);
  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }
  return res;
}

/*
----------------------------------------------------------------------------
  Filtered card getters
----------------------------------------------------------------------------
*/

nlohmann::json Database::getGuardianCards(Rarities rarity) {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Guardian' AND c.rarity = ?;";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }

  auto castRarity = static_cast<char>(rarity);
  sqlite3_bind_text(stmt, 1, &castRarity, 1, SQLITE_STATIC);

  auto res = this->getCards(stmt);
  return res;
}

nlohmann::json Database::getTraitorCards(Rarities rarity) {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Traitor' AND c.rarity = ?;";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }

  auto castRarity = static_cast<char>(rarity);
  sqlite3_bind_text(stmt, 1, &castRarity, 1, SQLITE_STATIC);

  auto res = this->getCards(stmt);
  return res;
}

nlohmann::json Database::getAssassinCards(Rarities rarity) {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Assassin' AND c.rarity = ?;";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }

  auto castRarity = static_cast<char>(rarity);
  sqlite3_bind_text(stmt, 1, &castRarity, 1, SQLITE_STATIC);

  auto res = this->getCards(stmt);
  return res;
}

nlohmann::json Database::getLeaderCards(Rarities rarity) {
  const char *query = "SELECT * FROM cards AS c JOIN roles AS r ON c.roleId = "
                      "r.id WHERE r.name = 'Leader' AND c.rarity = ?;";
  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    Log::errorf("Failed to prepare statement: {}", sqlite3_errmsg(db));
    return nlohmann::json::array();
  }

  auto castRarity = static_cast<char>(rarity);
  sqlite3_bind_text(stmt, 1, &castRarity, 1, SQLITE_STATIC);

  auto res = this->getCards(stmt);
  return res;
}

/*
----------------------------------------------------------------------------
  Getter for cards (stmt passed by reference)
----------------------------------------------------------------------------
*/

nlohmann::json Database::getCards(sqlite3_stmt *&stmt) {
  nlohmann::json result = nlohmann::json::array();
  int rc = sqlite3_step(stmt);
  while (rc == SQLITE_ROW) {
    nlohmann::json card;
    /*
     * Database schema: Cards
     * * ----------------------
     * id, name, rarity, text, roleid , rulings, url
     * ----------------------
     * Database schema: Roles
     * * ----------------------
     * id, name, role_url
     * * ---------------------
     *
     * JOINED schema: JOIN cards.roleId = roles.id
     * ----------------------
     * id, name, rarity, text, roleid, rulings, url,id, name, role_url
     */

    card["id"] = sqlite3_column_int(stmt, 0);
    card["name"] = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
    card["rarity"] =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    card["text"] = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
    card["roleid"] = sqlite3_column_int(stmt, 4);
    card["rulings"] =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 5));
    card["url"] = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 6));
    card["rolename"] =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 8));
    card["role_url"] =
        reinterpret_cast<const char *>(sqlite3_column_text(stmt, 9));
    result.push_back(card);
    rc = sqlite3_step(stmt);
  }
  if (rc != SQLITE_DONE) {
    Log::errorf("Failed to execute statement: {}", sqlite3_errmsg(db));
  }
  sqlite3_finalize(stmt);
  return result;
}
