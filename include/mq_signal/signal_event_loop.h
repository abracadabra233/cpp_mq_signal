#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

#include "mq_signal/signal_event.h"

namespace mq_signal {

class SignalEventLoop {
 public:
  SignalEventLoop();
  ~SignalEventLoop();

  // Poll for the next event with timeout
  // Returns nullopt if no event available within timeout
  // Note: When Signal is destroyed, a Disconnected event will be pushed
  // automatically
  std::optional<SignalEvent> poll(std::chrono::milliseconds timeout);

  // Internal: push event (called by Signal)
  void pushEvent(SignalEvent event);

 private:
  mutable std::mutex mutex_;
  std::condition_variable cv_;
  std::queue<SignalEvent> event_queue_;
};

}  // namespace mq_signal
