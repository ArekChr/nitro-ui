#pragma once

#include "MainThreadDispatcher.hpp"
#include <hermes/hermes.h>
#include <memory>
#include <rawfile/raw_file_manager.h>
#include <string>

namespace margelo::nitro::runtime {

// Owns one Hermes VM on the ArkTS main thread; ArkTS drives it through the N-API JSRuntime class.
class HarmonyRuntime final {
public:
  HarmonyRuntime();
  HarmonyRuntime(const HarmonyRuntime&) = delete;
  HarmonyRuntime& operator=(const HarmonyRuntime&) = delete;
  ~HarmonyRuntime();

  std::string evaluateFile(const std::string& path, const std::string& sourceURL);
  std::string evaluateRawFile(const NativeResourceManager* manager, const std::string& name);
  void setActive(bool active);
  void handleMemoryPressure();

private:
  std::string evaluate(const std::shared_ptr<const facebook::jsi::Buffer>& source, const std::string& sourceURL);

  std::unique_ptr<facebook::hermes::HermesRuntime> _runtime;
  std::shared_ptr<MainThreadDispatcher> _dispatcher;
};

} // namespace margelo::nitro::runtime
