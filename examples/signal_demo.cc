#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <thread>

#include "mq_signal/mq_signal.h"

using namespace mq_signal;

// ============================================================================
// Usage:
//   ./signal_demo <id> <role> [broker_host] [broker_port] [remote_id]
//
// Arguments:
//   id          - Local peer ID (e.g., "peer1", "user123")
//   role        - Signal role: "Caller" or "Callee"
//   broker_host - MQTT broker hostname (optional, default: "localhost")
//   broker_port - MQTT broker port (optional, default: 1883)
//   remote_id   - Remote peer ID to communicate with (optional)
//
// Examples:
//   # Start a Caller peer
//   ./signal_demo peer1 Caller localhost 1883 peer2
//
//   # Start a Callee peer
//   ./signal_demo peer2 Callee localhost 1883 peer1
//
//   # Start a peer without remote communication
//   ./signal_demo peer1 Caller
// ============================================================================

struct Config {
  std::string id;
  SignalRole role;
  MqttConfig mqtt_config;
  std::optional<std::string> remote_id;
};

// Parse command line arguments and return configuration
// Returns nullopt if arguments are invalid
std::optional<Config> parseArguments(int argc, char* argv[]) {
  if (argc < 3) {
    std::cerr << "Error: Missing required arguments\n" << std::endl;
    return std::nullopt;
  }

  Config config;

  // Required arguments
  config.id = argv[1];
  std::string role_str = argv[2];
  if (role_str == "Caller") {
    config.role = SignalRole::Caller;
  } else if (role_str == "Callee") {
    config.role = SignalRole::Callee;
  } else {
    std::cerr << "Error: role must be 'Caller' or 'Callee', got: " << role_str
              << std::endl;
    return std::nullopt;
  }

  // Optional arguments
  if (argc > 3) {
    config.mqtt_config.broker_host = argv[3];
  }
  if (argc > 4) {
    try {
      config.mqtt_config.broker_port =
          static_cast<uint16_t>(std::stoi(argv[4]));
    } catch (const std::exception& e) {
      std::cerr << "Error: Invalid broker_port: " << argv[4] << std::endl;
      return std::nullopt;
    }
  }
  if (argc > 5) {
    config.remote_id = argv[5];
  }

  return config;
}

// Print usage information
void printUsage(const char* program_name) {
  std::cout << "Usage: " << program_name
            << " <id> <role> [broker_host] [broker_port] [remote_id]"
            << std::endl;
  std::cout << std::endl;
  std::cout << "Required arguments:" << std::endl;
  std::cout << "  id          Local peer ID (e.g., peer1, user123)"
            << std::endl;
  std::cout << "  role        Signal role: Caller or Callee" << std::endl;
  std::cout << std::endl;
  std::cout << "Optional arguments:" << std::endl;
  std::cout << "  broker_host MQTT broker hostname (default: localhost)"
            << std::endl;
  std::cout << "  broker_port MQTT broker port (default: 1883)" << std::endl;
  std::cout << "  remote_id   Remote peer ID to communicate with" << std::endl;
  std::cout << std::endl;
  std::cout << "Examples:" << std::endl;
  std::cout << "  # Start a Caller peer communicating with peer2" << std::endl;
  std::cout << "  " << program_name << " peer1 Caller localhost 1883 peer2"
            << std::endl;
  std::cout << std::endl;
  std::cout << "  # Start a Callee peer communicating with peer1" << std::endl;
  std::cout << "  " << program_name << " peer2 Callee localhost 1883 peer1"
            << std::endl;
  std::cout << std::endl;
  std::cout << "  # Start a peer without remote communication" << std::endl;
  std::cout << "  " << program_name << " peer1 Caller" << std::endl;
}

// Print event information
void printEvent(const SignalEvent& event) {
  switch (event.type) {
    case SignalEvent::Type::Connected:
      std::cout << "[Event] Connected to MQTT broker" << std::endl;
      break;
    case SignalEvent::Type::Disconnected:
      std::cout << "[Event] Disconnected from MQTT broker" << std::endl;
      break;
    case SignalEvent::Type::RemoteOnline: {
      const auto& remote_id = std::get<std::string>(event.data);
      std::cout << "[Event] Remote peer online: " << remote_id << std::endl;
      break;
    }
    case SignalEvent::Type::RemoteOffline: {
      const auto& remote_id = std::get<std::string>(event.data);
      std::cout << "[Event] Remote peer offline: " << remote_id << std::endl;
      break;
    }
    case SignalEvent::Type::SignalMessage: {
      const auto& payload = std::get<SignalPayload>(event.data);
      std::cout << "[Event] Signal message from: " << payload.from_id
                << ", type: " << to_string(payload.signal_type)
                << ", payload: " << payload.payload << std::endl;
      break;
    }
  }
}

// Event handler thread function
// Exits when Disconnected event is received (Signal is destroyed)
void eventHandlerThread(std::shared_ptr<Signal> signal,
                        std::shared_ptr<SignalEventLoop> event_loop) {
  std::cout << "[Event Thread] Started" << std::endl;

  bool should_exit = false;
  while (!should_exit) {
    // Poll for events with 100ms timeout
    auto event = event_loop->poll(std::chrono::milliseconds(100));
    if (event.has_value()) {
      printEvent(event.value());

      // Exit when Signal is destroyed (Disconnected event)
      if (event->type == SignalEvent::Type::Disconnected) {
        std::cout << "[Event Thread] Received Disconnected, exiting..."
                  << std::endl;
        should_exit = true;
      }
    }
  }

  std::cout << "[Event Thread] Stopped" << std::endl;
}

// Setup remote communication: subscribe to remote peer status and send test
// messages
void setupRemoteCommunication(std::shared_ptr<Signal> signal,
                              const std::string& local_id,
                              const std::string& remote_id,
                              SignalRole local_role) {
  // Determine remote role (opposite of local role)
  SignalRole remote_role = (local_role == SignalRole::Caller)
                               ? SignalRole::Callee
                               : SignalRole::Caller;

  std::cout << "[Main] Subscribing to remote peer: " << remote_id << std::endl;
  signal->subscribeRemoteStatus(remote_id, remote_role);

  // Wait for subscription to complete
  std::this_thread::sleep_for(std::chrono::seconds(1));

  // Send test messages
  std::cout << "[Main] Sending test messages..." << std::endl;
  for (int i = 0; i < 3; ++i) {
    SignalPayload payload;
    payload.from_id = local_id;
    payload.payload = "Test message " + std::to_string(i);
    payload.signal_type = SignalType::Offer;

    if (signal->publishSignalMessage(remote_id, payload, remote_role)) {
      std::cout << "[Main] Message " << i << " sent successfully" << std::endl;
    } else {
      std::cout << "[Main] Failed to send message " << i << std::endl;
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}

int main(int argc, char* argv[]) {
  // Parse command line arguments
  auto config_opt = parseArguments(argc, argv);
  if (!config_opt.has_value()) {
    printUsage(argv[0]);
    return 1;
  }

  const auto& config = config_opt.value();

  // Print configuration
  std::cout << "=== MQ Signal Demo ===" << std::endl;
  std::cout << "Local ID: " << config.id << std::endl;
  std::cout << "Role: " << to_string(config.role) << std::endl;
  std::cout << "Broker: " << config.mqtt_config.broker_host << ":"
            << config.mqtt_config.broker_port << std::endl;
  if (config.remote_id.has_value()) {
    std::cout << "Remote ID: " << config.remote_id.value() << std::endl;
  }
  std::cout << std::endl;

  // Create Signal and EventLoop
  auto [signal, event_loop] =
      Signal::create(config.id, config.role, config.mqtt_config);
  std::cout << "[Main] Signal and EventLoop created" << std::endl;

  // Start event handler thread
  // The thread will automatically exit when Signal is destroyed
  // (it receives a Disconnected event)
  std::thread event_thread(eventHandlerThread, signal, event_loop);

  // Wait for MQTT connection to establish
  std::cout << "[Main] Waiting for MQTT connection..." << std::endl;
  std::this_thread::sleep_for(std::chrono::seconds(2));

  // Setup remote communication if remote_id is provided
  if (config.remote_id.has_value()) {
    setupRemoteCommunication(signal, config.id, config.remote_id.value(),
                             config.role);
  } else {
    std::cout << "[Main] No remote_id provided, waiting for events..."
              << std::endl;
  }

  // Run for a while to demonstrate the system
  std::cout << "[Main] Running for 30 seconds..." << std::endl;
  std::this_thread::sleep_for(std::chrono::seconds(30));

  // Cleanup: destroy Signal which will push Disconnected event
  // The event thread will exit when it receives the Disconnected event
  std::cout << "[Main] Shutting down..." << std::endl;
  signal.reset();  // Explicitly destroy Signal to trigger Disconnected event
  event_thread.join();

  std::cout << "[Main] Done" << std::endl;
  return 0;
}
