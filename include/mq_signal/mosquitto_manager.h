#pragma once

#include <stdexcept>

namespace mq_signal {

class MosquittoManager {
 private:
  MosquittoManager();
  ~MosquittoManager();
  MosquittoManager(const MosquittoManager&) = delete;
  MosquittoManager& operator=(const MosquittoManager&) = delete;

 public:
  static MosquittoManager& getInstance();
  static void initialize();
};

}  // namespace mq_signal
