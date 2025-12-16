#pragma once

#include <string>

#include "mq_signal/types.h"

namespace mq_signal {

struct SignalPayload {
  std::string from_id;
  std::string payload;  // SDP or candidate string
  SignalType signal_type;

  SignalPayload() = default;

  SignalPayload(std::string from_id, std::string payload, SignalType type)
      : from_id(std::move(from_id)),
        payload(std::move(payload)),
        signal_type(type) {}
};

}  // namespace mq_signal
