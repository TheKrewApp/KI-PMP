#include "database/database.hpp"
#include "version.hpp"

#include "config/cfg.hpp"
#include "game/game.hpp"
#include "internal/player.hpp"
#include "log/log.hpp"
#include "message/message.hpp"
#include "threads/cleaner.hpp"

#include <memory>
#include <string>
#include <uWebSockets/App.h>

void running() {
  Log::infof("Server is running on port {}", CFG::getValue<int>("port"));
}

void error() {
  Log::errorf("Server failed to start on port {}", CFG::getValue<int>("port"));
}

int main() {
  CFG::getInstance();

  Cleaner playerCleaner;
  playerCleaner.start([&]() { playerCleaner.cleanupPlayers(); },
                      CFG::getValue<int>("clean_interval"));

  Log::debugf("ssl_key = {}", CFG::getValue<std::string>("ssl_key"));
  Log::debugf("ssl_cert = {}", CFG::getValue<std::string>("ssl_cert"));
  Log::debugf("port = {}", CFG::getValue<int>("port"));

  uWS::SSLApp(
      {
          .key_file_name = CFG::getValue<std::string>("ssl_key").c_str(),
          .cert_file_name = CFG::getValue<std::string>("ssl_cert").c_str(),
      })
      .ws<PerSocketData>(
          "/*",
          {
              .upgrade =
                  [](auto *res, auto *req, auto *context) {
                    Log::debugln("WebSocket upgrade request received");
                    // Get the path
                    std::string_view pathView = req->getUrl();

                    std::string path =
                        pathView.empty() ? "/" : std::string(pathView);

                    // Check if the path starts with a slash
                    path.erase(0, 1);

                    Log::debugf("WebSocket upgrade for path: {}", path);
                    auto id = std::make_unique<std::string>(path);

                    Log::debugf("Creating player with ID: {}", *id);
                    Game::createPlayer(*id, nullptr);

                    res->template upgrade<PerSocketData>(
                        {std::move(id)}, req->getHeader("sec-websocket-key"),
                        req->getHeader("sec-websocket-protocol"),
                        req->getHeader("sec-websocket-extensions"), context);
                  },

              .open =
                  [](auto *ws) {
                    Log::debugln("WebSocket connection opened");
                    auto *psd = ws->getUserData();
                    if (!psd) {
                      Log::errorln("PerSocketData or Player pointer is null!");
                      return;
                    }

                    Log::debugf("WebSocket opened for player ID: {}", *psd->id);

                    Player *player = Game::getPlayer(*psd->id);

                    if (!player) {
                      Log::errorf("Player with id {} not found", *psd->id);
                      return;
                    }

                    if (!player->isConnected()) {
                      Game::reconnectPlayer(*psd->id, ws);
                    }

                    Log::infof("Player {} connected", player->getId());
                  },
              .message =
                  [](auto *ws, std::string_view messageView,
                     uWS::OpCode opCode) {
                    Log::debugf("Message received: {}", messageView);
                    // Create message context
                    auto msg = Message(messageView);
                    // Handle the message
                    msg.handleRequest(ws);

                    auto *psd = ws->getUserData();
                    if (!psd || !psd->id) {
                      Log::errorln("PerSocketData or Player pointer is null!");
                      return;
                    }

                    Log::debugf("Message received from player ID: {}",
                                *psd->id);
                    Player *player = Game::getPlayer(*psd->id);

                    // Log the message
                    Log::debugf("Lobby Id: {}, Player Id: {}, PlayerCount:{} ",
                                player->getLobby()
                                    ? player->getLobby()->getCode()
                                    : "N/A",
                                player->getId(),
                                player->getLobby()
                                    ? player->getLobby()->getPlayerCount()
                                    : 0);
                  },
              .close =
                  [](auto *ws, int code, std::string_view message) {
                    auto *psd = ws->getUserData();
                    if (!psd || !psd->id) {
                      Log::errorln("PerSocketData or Player pointer is null!");
                      return;
                    }
                    Player *player = Game::getPlayer(*psd->id);

                    if (!player) {
                      Log::errorf("Player with id {} not found", *psd->id);
                      return;
                    }

                    // Disconnect the player
                    Game::disconnectPlayer(*psd->id);

                    Game::deleteMarkedLobbies();

                    Log::infof("Player {} disconnected and has been moved to "
                               "Inactive Players",
                               psd->id->c_str());
                  },
          })
      .listen(CFG::getValue<int>("port"),
              [](auto *listen_socket) {
                if (listen_socket) {
                  running();
                  Log::infof("Build version: {}", build);
                } else {
                  error();
                }
              })
      .run();

  return 0;
}
