#include "mq_signal/signal_event_loop.h"

namespace mq_signal {

SignalEventLoop::SignalEventLoop() {}

SignalEventLoop::~SignalEventLoop() {
  // Notify any waiting threads
  cv_.notify_all();
}

std::optional<SignalEvent> SignalEventLoop::poll(
    std::chrono::milliseconds timeout) {
  std::unique_lock<std::mutex> lock(mutex_);

  // Wait for event or timeout
  if (timeout.count() == 0) {
    // Non-blocking poll
    if (event_queue_.empty()) {
      return std::nullopt;
    }
  } else {
    // Blocking poll with timeout
    bool event_available =
        cv_.wait_for(lock, timeout, [this] { return !event_queue_.empty(); });

    if (!event_available) {
      return std::nullopt;  // Timeout
    }
  }

  // Pop and return event
  if (event_queue_.empty()) {
    return std::nullopt;
  }

  SignalEvent event = std::move(event_queue_.front());
  event_queue_.pop();
  return event;
}

void SignalEventLoop::pushEvent(SignalEvent event) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    event_queue_.push(std::move(event));
  }
  cv_.notify_one();
}

}  // namespace mq_signal
