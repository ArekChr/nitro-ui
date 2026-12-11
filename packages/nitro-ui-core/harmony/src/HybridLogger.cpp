#include <NitroUICore/HybridLogger.hpp>
#include <hilog/log.h>

namespace margelo::nitro::core {
namespace {
  constexpr unsigned int domain = 0x4E55;
  void write(::LogLevel level, const std::string& message) {
    OH_LOG_Print(LOG_APP, level, domain, "NitroUI", "%{public}s", message.c_str());
  }
} // namespace
void HybridLogger::debug(const std::string& message) {
  write(LOG_DEBUG, message);
}
void HybridLogger::info(const std::string& message) {
  write(LOG_INFO, message);
}
void HybridLogger::warn(const std::string& message) {
  write(LOG_WARN, message);
}
void HybridLogger::error(const std::string& message) {
  write(LOG_ERROR, message);
}
} // namespace margelo::nitro::core
