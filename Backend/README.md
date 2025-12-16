# MTG Treachery Backend

A scalable, multiplayer backend server for the Treachery game, built with C++ and uWebSockets.
Handles player connections, lobby management, game logic, and persistent data storage via SQLite.

---

## Features

- **WebSocket Server:** Secure, high-performance communication using uWebSockets and SSL.
- **Lobby System:** Dynamic creation, joining, and management of game lobbies.
- **Player Management:** Handles player connections, reconnections, and time-to-live (TTL) for inactive players.
- **Game Logic:** Supports role assignment, game state transitions, and in-game actions.
- **Database Integration:** Uses SQLite for persistent storage of cards, roles, and rarities.
- **Configurable:** Loads settings (SSL keys, port, log level, etc.) from a JSON config file.
- **Automated Cleanup:** Background thread removes inactive players and cleans up resources.
- **Logging:** Flexible log levels and structured output for debugging and monitoring.

---

## Getting Started

### Prerequisites

- C++20 or newer
- [CMake](https://cmake.org/)
- [uWebSockets](https://github.com/uNetworking/uWebSockets)
- [SQLite3](https://www.sqlite.org/cintro.html)
- [nlohmann/json](https://github.com/nlohmann/json)

### Building

1. Clone the repository.
2. Ensure `libusockets.so` and `libusockets.so.<version>` are available in your build or system library path.
3. Run CMake and build:
   ```bash
    cd scripts
    ./build.sh 
   ```

4. Copy your config file to `~/.config/mtg_treachery/config.json` or set up your own.

### Running

`LD_LIBRARY_PATH=$PWD ./treachery_server`

Or move the required .so files to /usr/local/lib and run ldconfig.

---

## Configuration

Edit ~/.config/mtg_treachery/config.json to set:

• ssl_key: Path to SSL key file
• ssl_cert: Path to SSL certificate file
• port: Server port
• log_level: Log verbosity (ERROR, WARN, SILENT, DEBUG)
• clean_interval: Player cleanup interval (seconds)
• max_idle_time: Player TTL before removal (seconds)

---

## Project Structure

• `src/config/`: Configuration loader and tilde expansion
• `src/database/`: SQLite database access, card/role queries
• `src/game/`: Game logic, player/lobby management
• `src/internal/`: Lobby and player classes
• `src/log/`: Logging utilities [Logger](https://github.com/the-krew/logger)
• `src/message/`: Message parsing and handling
• `src/threads/`: Cleaner thread for resource management
• `main.cpp`: Server entry point

---

## API Overview

• WebSocket Endpoints:
 • Connect: /DEV?player_id
 • Messages: JSON format, e.g.
  • Create lobby: `{"type": "lobby", "method": "create", "body": { "code": "1" }}`
  • Join lobby: `{"type": "lobby", "method": "join", "body": { "code": "1" }}`

• Roles:
 • Guardian, Traitor, Assassin, Leader
• Rarities:
 • Uncommon, Rare, Mythic

### Testing commnands
• Use WebSocket clients like [websocat](https://github.com/vi/websocat) or browser extensions to test endpoints.
• Example: `websocat wss://localhost:3000/$id` (replace `$id` with a unique player ID).

```json
// Create lobby
{"type": "lobby", "method": "create", "body": { "code": "1" }}
// Join lobby
{"type": "lobby", "method": "join", "body": { "code": "1" }}

// Unveil card to all players
{"type":"game","method":"unveil","body":{"code":"1"}}

// Start game with different rarities
{"type": "game", "method": "start", "body": { "code": "1", "rarity": "any" }}
{"type": "game", "method": "start", "body": { "code": "1", "rarity": "U" }}
{"type": "game", "method": "start", "body": { "code": "1", "rarity": "R" }}
{"type": "game", "method": "start", "body": { "code": "1", "rarity": "M" }}
// Stop game
{"type": "game", "method": "stop", "body": { "code": "1" }}
```

## Database Schema
The SQLite database contains the following tables:
- `cards`: Stores card details (id, roleid, name, text, rarity, rulings, url).
- `roles`: Defines player roles (id, name).

Database is pre-populated with cards and roles. Get it from [here](https://github.com/the-krew/mtg-treachery-database).

---

## Contributing

Currently a solo project, but open to collaboration! Feel free to open issues, pull requests, or reach out if you’re interested.

---

## License

MIT (see LICENSE file)

---

## Author

• [the-krew](https://github.com/the-krew)
• [thekrew.app](https://thekrew.app)

