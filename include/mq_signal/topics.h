#pragma once

#include <optional>
#include <string>

#include "mq_signal/types.h"

namespace mq_signal {

// Get status topic for a given id and role
inline std::string get_status_topic(const std::string& id, SignalRole role) {
  return to_string(role) + "/" + id + "/status";
}

// Get signal topic for a given id and role
inline std::string get_signal_topic(const std::string& id, SignalRole role) {
  return to_string(role) + "/" + id + "/signal";
}

// Extract id from status topic, returns nullopt if topic doesn't match pattern
std::optional<std::string> split_status_topic(const std::string& topic);

// Extract id from signal topic, returns nullopt if topic doesn't match pattern
std::optional<std::string> split_signal_topic(const std::string& topic);

}  // namespace mq_signal
