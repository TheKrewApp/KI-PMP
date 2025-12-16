#ifndef DATABASE_HPP
#define DATABASE_HPP

#include "log/log.hpp"
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include <string>

enum class Roles {
  GUARDIAN = 1,
  TRAITOR = 2,
  ASSASSIN = 3,
  LEADER = 4,
};

enum class Rarities {
  UNCOMMON = 'U',
  RARE = 'R',
  MYTHIC = 'M',
};

class Database {
public:
  // Initialize
  static auto getInstance(std::string db_name) -> Database *;

  // Instance getter
  static auto getInstance() -> Database *;

  template <typename Roles> nlohmann::json getCardsByRole(Roles role) {
    switch (role) {
    case Roles::GUARDIAN:
      return this->getGuardianCards();
    case Roles::TRAITOR:
      return this->getTraitorCards();
    case Roles::ASSASSIN:
      return this->getAssassinCards();
    case Roles::LEADER:
      return this->getLeaderCards();
    default:
      Log::errorf("Invalid role specified in getCardsByRole");
      return nlohmann::json::array();
    }
  };

  template <typename Roles, typename Rarities>
  nlohmann::json getCardsByRoleAndRarity(Roles role, Rarities rarity) {
    switch (role) {
    case Roles::GUARDIAN:
      return this->getGuardianCards(rarity);
    case Roles::TRAITOR:
      return this->getTraitorCards(rarity);
    case Roles::ASSASSIN:
      return this->getAssassinCards(rarity);
    case Roles::LEADER:
      return this->getLeaderCards(rarity);
    default:
      Log::errorf("Invalid role specified in getCardsByRoleAndRarity");
      return nlohmann::json::array();
    }
  };

private:
  // Singleton instance
  Database(std::string db_name);
  ~Database() {};
  Database(const Database &) = delete;
  Database &operator=(const Database &) = delete;

  // Instance of the database
  Database *instance;

  // SQLite3 database connection
  sqlite3 *db;

  // Get cards without filters
  nlohmann::json getGuardianCards();
  nlohmann::json getTraitorCards();
  nlohmann::json getAssassinCards();
  nlohmann::json getLeaderCards();

  // Get cards with filters
  nlohmann::json getGuardianCards(Rarities rarity);
  nlohmann::json getTraitorCards(Rarities rarity);
  nlohmann::json getAssassinCards(Rarities rarity);
  nlohmann::json getLeaderCards(Rarities rarity);

  // Get cards (pass stmt by reference)
  nlohmann::json getCards(sqlite3_stmt *&stmt);
};

#endif // !DATABASE_HPP
