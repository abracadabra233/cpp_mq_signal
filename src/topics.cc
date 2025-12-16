#include "mq_signal/topics.h"

#include <regex>

namespace mq_signal {

std::optional<std::string> split_status_topic(const std::string& topic) {
  static const std::regex status_pattern(R"(^(caller|callee)/([^/]+)/status$)");
  std::smatch matches;
  if (std::regex_match(topic, matches, status_pattern)) {
    return matches[2].str();
  }
  return std::nullopt;
}

std::optional<std::string> split_signal_topic(const std::string& topic) {
  static const std::regex signal_pattern(R"(^(caller|callee)/([^/]+)/signal$)");
  std::smatch matches;
  if (std::regex_match(topic, matches, signal_pattern)) {
    return matches[2].str();
  }
  return std::nullopt;
}

}  // namespace mq_signal
