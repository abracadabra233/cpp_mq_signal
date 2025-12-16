#pragma once

#include <string>
#include <variant>

#include "mq_signal/message.h"

namespace mq_signal {

struct SignalEvent {
  enum class Type {
    SignalMessage,  // SignalPayload
    RemoteOnline,   // std::string (remote_id)
    RemoteOffline,  // std::string (remote_id)
    Connected,      // no data
    Disconnected    // no data
  };

  Type type;
  std::variant<SignalPayload, std::string, std::monostate> data;

  // Factory methods
  static SignalEvent makeSignalMessage(const SignalPayload& payload) {
    SignalEvent event;
    event.type = Type::SignalMessage;
    event.data = payload;
    return event;
  }

  static SignalEvent makeRemoteOnline(const std::string& remote_id) {
    SignalEvent event;
    event.type = Type::RemoteOnline;
    event.data = remote_id;
    return event;
  }

  static SignalEvent makeRemoteOffline(const std::string& remote_id) {
    SignalEvent event;
    event.type = Type::RemoteOffline;
    event.data = remote_id;
    return event;
  }

  static SignalEvent makeConnected() {
    SignalEvent event;
    event.type = Type::Connected;
    event.data = std::monostate{};
    return event;
  }

  static SignalEvent makeDisconnected() {
    SignalEvent event;
    event.type = Type::Disconnected;
    event.data = std::monostate{};
    return event;
  }
};

}  // namespace mq_signal
