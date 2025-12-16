#pragma once

#include <stdexcept>
#include <string>

namespace mq_signal {

enum class SignalRole { Caller, Callee };

enum class SignalType { Offer, Answer, Candidate };

enum class PeerStatus { Online, Offline };

// Helper functions for string conversion
inline std::string to_string(SignalRole role) {
  return role == SignalRole::Caller ? "caller" : "callee";
}

inline std::string to_string(SignalType type) {
  switch (type) {
    case SignalType::Offer:
      return "offer";
    case SignalType::Answer:
      return "answer";
    case SignalType::Candidate:
      return "candidate";
    default:
      return "unknown";
  }
}

inline std::string to_string(PeerStatus status) {
  return status == PeerStatus::Online ? "online" : "offline";
}

inline SignalType signal_type_from_string(const std::string& str) {
  if (str == "offer") return SignalType::Offer;
  if (str == "answer") return SignalType::Answer;
  if (str == "candidate") return SignalType::Candidate;
  throw std::invalid_argument("Unknown signal type: " + str);
}

inline PeerStatus peer_status_from_string(const std::string& str) {
  if (str == "online") return PeerStatus::Online;
  if (str == "offline") return PeerStatus::Offline;
  throw std::invalid_argument("Unknown peer status: " + str);
}

}  // namespace mq_signal
