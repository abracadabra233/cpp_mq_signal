#pragma once

#include <optional>
#include <string>

namespace mq_signal {

struct MqttConfig {
  std::string broker_host = "localhost";
  uint16_t broker_port = 1883;
  std::optional<std::string> username;
  std::optional<std::string> password;
  uint64_t keep_alive = 60;
  bool clean_session = true;
  int qos = 2;  // QoS level (0, 1, or 2)

  MqttConfig() = default;

  MqttConfig(std::string host, uint16_t port)
      : broker_host(std::move(host)), broker_port(port) {}

  MqttConfig(std::string host, uint16_t port, std::optional<std::string> user,
             std::optional<std::string> pass)
      : broker_host(std::move(host)),
        broker_port(port),
        username(std::move(user)),
        password(std::move(pass)) {}
};

}  // namespace mq_signal
