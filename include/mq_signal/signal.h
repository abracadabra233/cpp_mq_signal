#pragma once

#include <mosquitto.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "mq_signal/config.h"
#include "mq_signal/message.h"
#include "mq_signal/signal_event_loop.h"
#include "mq_signal/types.h"

namespace mq_signal {

class Signal {
 public:
  // Factory method: create Signal and EventLoop (similar to Rust's new)
  static std::pair<std::shared_ptr<Signal>, std::shared_ptr<SignalEventLoop>>
  create(const std::string& id, SignalRole role, const MqttConfig& config);

  ~Signal();

  // Publish signal message to remote peer
  bool publishSignalMessage(const std::string& remote_id,
                            const SignalPayload& payload,
                            SignalRole remote_role);

  // Subscribe to remote peer's status topic
  bool subscribeRemoteStatus(const std::string& remote_id,
                             SignalRole remote_role);

  // Unsubscribe from remote peer's status topic
  bool unsubscribeRemoteStatus(const std::string& remote_id,
                               SignalRole remote_role);

 private:
  Signal(const std::string& id, SignalRole role, const MqttConfig& config,
         SignalEventLoop* event_loop);

  // MQTT callbacks (static methods)
  static void onMqttConnect(struct mosquitto* mosq, void* obj, int result);
  static void onMqttMessage(struct mosquitto* mosq, void* obj,
                            const struct mosquitto_message* message);
  static void onMqttDisconnect(struct mosquitto* mosq, void* obj, int rc);

  void publishOnlineStatus();
  void handlePublishMessage(const struct mosquitto_message* message);

  std::string id_;
  SignalRole role_;
  MqttConfig config_;
  struct mosquitto* mosq_;
  std::string status_topic_;
  std::string signal_topic_;
  SignalEventLoop* event_loop_;  // Non-owning reference
};

}  // namespace mq_signal
