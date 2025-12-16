#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include "internal/player.hpp"
#include "message/request.hpp"

#include <string>
#include <string_view>
#include <uWebSockets/App.h>

class Message {
public:
  Message(const std::string_view &raw);
  ~Message();

  void handleRequest(uWS::WebSocket<true, true, PerSocketData> *ws);

private:
  // Prevent copying
  Message(const Message &) = delete;
  Message &operator=(const Message &) = delete;

  // Prevent moving
  Message(Message &&) = delete;
  Message &operator=(Message &&) = delete;

  Request *context_;
};

#endif // MESSAGE_HPP
