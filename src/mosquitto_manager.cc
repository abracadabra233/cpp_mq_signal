#include "mq_signal/mosquitto_manager.h"

#include <mosquitto.h>

namespace mq_signal {

MosquittoManager& MosquittoManager::getInstance() {
  static MosquittoManager instance;
  return instance;
}

MosquittoManager::MosquittoManager() {
  int rc = mosquitto_lib_init();
  if (rc != MOSQ_ERR_SUCCESS) {
    throw std::runtime_error("Failed to initialize mosquitto library");
  }
}

MosquittoManager::~MosquittoManager() { mosquitto_lib_cleanup(); }

void MosquittoManager::initialize() { getInstance(); }

}  // namespace mq_signal
