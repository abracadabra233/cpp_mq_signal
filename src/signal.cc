#include "mq_signal/signal.h"

#include <mosquitto.h>

#include <cstring>
#include <nlohmann/json.hpp>
#include <stdexcept>

#include "mq_signal/mosquitto_manager.h"
#include "mq_signal/topics.h"
#include "mq_signal/types.h"

namespace mq_signal {

constexpr const char* ONLINE_MSG = "online";
constexpr const char* OFFLINE_MSG = "offline";

std::pair<std::shared_ptr<Signal>, std::shared_ptr<SignalEventLoop>>
Signal::create(const std::string& id, SignalRole role,
               const MqttConfig& config) {
  auto event_loop = std::make_shared<SignalEventLoop>();
  auto signal =
      std::shared_ptr<Signal>(new Signal(id, role, config, event_loop.get()));
  return {signal, event_loop};
}

Signal::Signal(const std::string& id, SignalRole role, const MqttConfig& config,
               SignalEventLoop* event_loop)
    : id_(id), role_(role), config_(config), event_loop_(event_loop) {
  // Initialize mosquitto library
  MosquittoManager::initialize();

  status_topic_ = get_status_topic(id, role);
  signal_topic_ = get_signal_topic(id, role);

  // Create mosquitto client
  std::string client_id = id + "_" + to_string(role);
  mosq_ = mosquitto_new(client_id.c_str(), config.clean_session, this);
  if (!mosq_) {
    throw std::runtime_error("Failed to create mosquitto instance");
  }

  // Set credentials if provided
  if (config.username.has_value() && config.password.has_value()) {
    int rc = mosquitto_username_pw_set(mosq_, config.username->c_str(),
                                       config.password->c_str());
    if (rc != MOSQ_ERR_SUCCESS) {
      mosquitto_destroy(mosq_);
      throw std::runtime_error("Failed to set MQTT credentials");
    }
  }

  // Set last will and testament
  mosquitto_will_set(mosq_, status_topic_.c_str(), strlen(OFFLINE_MSG),
                     OFFLINE_MSG, config.qos, true);

  // Set callbacks
  mosquitto_connect_callback_set(mosq_, Signal::onMqttConnect);
  mosquitto_message_callback_set(mosq_, Signal::onMqttMessage);
  mosquitto_disconnect_callback_set(mosq_, Signal::onMqttDisconnect);

  // Set reconnect settings
  mosquitto_reconnect_delay_set(mosq_, 1, 30, true);

  // Connect to broker
  int rc =
      mosquitto_connect(mosq_, config.broker_host.c_str(), config.broker_port,
                        static_cast<int>(config.keep_alive));
  if (rc != MOSQ_ERR_SUCCESS) {
    // Log warning but continue - connection will retry
  }

  // Start mosquitto loop (creates internal thread)
  mosquitto_loop_start(mosq_);
}

Signal::~Signal() {
  if (mosq_) {
    // Publish offline status
    mosquitto_publish(mosq_, nullptr, status_topic_.c_str(),
                      strlen(OFFLINE_MSG), OFFLINE_MSG, config_.qos, true);

    // Disconnect and stop loop (stops internal thread)
    mosquitto_disconnect(mosq_);
    mosquitto_loop_stop(mosq_, true);
    mosquitto_destroy(mosq_);
  }

  // Notify event loop that signal is shutting down
  // This allows user threads to gracefully exit when they receive Disconnected event
  if (event_loop_) {
    event_loop_->pushEvent(SignalEvent::makeDisconnected());
  }
}

bool Signal::publishSignalMessage(const std::string& remote_id,
                                  const SignalPayload& payload,
                                  SignalRole remote_role) {
  std::string topic = get_signal_topic(remote_id, remote_role);

  // Serialize to JSON
  nlohmann::json json_msg;
  json_msg["from_id"] = payload.from_id;
  json_msg["payload"] = payload.payload;
  json_msg["signal_type"] = to_string(payload.signal_type);

  std::string json_str = json_msg.dump();

  int rc = mosquitto_publish(mosq_, nullptr, topic.c_str(),
                             static_cast<int>(json_str.length()),
                             json_str.c_str(), config_.qos, false);

  return rc == MOSQ_ERR_SUCCESS;
}

bool Signal::subscribeRemoteStatus(const std::string& remote_id,
                                   SignalRole remote_role) {
  std::string topic = get_status_topic(remote_id, remote_role);
  int rc = mosquitto_subscribe(mosq_, nullptr, topic.c_str(), config_.qos);
  return rc == MOSQ_ERR_SUCCESS;
}

bool Signal::unsubscribeRemoteStatus(const std::string& remote_id,
                                     SignalRole remote_role) {
  std::string topic = get_status_topic(remote_id, remote_role);
  int rc = mosquitto_unsubscribe(mosq_, nullptr, topic.c_str());
  return rc == MOSQ_ERR_SUCCESS;
}

void Signal::publishOnlineStatus() {
  int rc = mosquitto_publish(mosq_, nullptr, status_topic_.c_str(),
                             strlen(ONLINE_MSG), ONLINE_MSG, config_.qos, true);
  // Note: We don't log here since we don't have access to logger in this
  // library The caller can check the result if needed
}

void Signal::handlePublishMessage(const struct mosquitto_message* message) {
  if (message->payloadlen <= 0) {
    return;
  }

  std::string topic(message->topic);
  std::string payload(static_cast<const char*>(message->payload),
                      message->payloadlen);

  // Check if it's a status topic
  if (auto remote_id = split_status_topic(topic)) {
    try {
      PeerStatus status = peer_status_from_string(payload);
      if (status == PeerStatus::Online) {
        event_loop_->pushEvent(
            SignalEvent::makeRemoteOnline(remote_id.value()));
      } else if (status == PeerStatus::Offline) {
        event_loop_->pushEvent(
            SignalEvent::makeRemoteOffline(remote_id.value()));
      }
    } catch (const std::exception&) {
      // Invalid status, ignore
    }
  }
  // Check if it's a signal topic
  else if (split_signal_topic(topic).has_value()) {
    try {
      auto json_msg = nlohmann::json::parse(payload);
      SignalPayload signal_payload;
      signal_payload.from_id = json_msg["from_id"];
      signal_payload.payload = json_msg["payload"];
      signal_payload.signal_type =
          signal_type_from_string(json_msg["signal_type"]);

      event_loop_->pushEvent(SignalEvent::makeSignalMessage(signal_payload));
    } catch (const std::exception&) {
      // Invalid JSON or missing fields, ignore
    }
  }
}

// MQTT callback implementations (static methods)
void Signal::onMqttConnect(struct mosquitto* mosq, void* obj, int result) {
  Signal* signal = static_cast<Signal*>(obj);

  if (result == 0) {
    // Connected successfully
    signal->publishOnlineStatus();
    // Subscribe to own signal topic
    std::string signal_topic = get_signal_topic(signal->id_, signal->role_);
    mosquitto_subscribe(mosq, nullptr, signal_topic.c_str(),
                        signal->config_.qos);
    signal->event_loop_->pushEvent(SignalEvent::makeConnected());
  } else {
    // Connection failed
    signal->event_loop_->pushEvent(SignalEvent::makeDisconnected());
  }
}

void Signal::onMqttMessage(struct mosquitto* mosq, void* obj,
                           const struct mosquitto_message* message) {
  Signal* signal = static_cast<Signal*>(obj);
  signal->handlePublishMessage(message);
}

void Signal::onMqttDisconnect(struct mosquitto* mosq, void* obj, int rc) {
  Signal* signal = static_cast<Signal*>(obj);
  signal->event_loop_->pushEvent(SignalEvent::makeDisconnected());
}

}  // namespace mq_signal
