#pragma once

#include "MainThreadDispatcher.hpp"
#include <NitroUIRenderer/HarmonyDisplay.hpp>
#include <arkui/native_node.h>
#include <hermes/hermes.h>
#include <memory>
#include <rawfile/raw_file_manager.h>
#include <string>

namespace margelo::nitro::renderer {
class HybridWindow;
}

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
  // Creates the window from the root the bundle registered and shows it in an ArkTS ContentSlot.
  void attachWindow(ArkUI_NodeContentHandle content, const renderer::HarmonyDisplay& display);
  void resize(const renderer::HarmonyDisplay& display);
  // Removes the window from its ContentSlot; call before the ArkTS NodeContent is released.
  void detachWindow();

private:
  std::string evaluate(const std::shared_ptr<const facebook::jsi::Buffer>& source, const std::string& sourceURL);

  std::unique_ptr<facebook::hermes::HermesRuntime> _runtime;
  std::shared_ptr<MainThreadDispatcher> _dispatcher;
  std::shared_ptr<renderer::HybridWindow> _window;
  bool _active = true;
  bool _resizePending = false;
  bool _densityChangedWhileInactive = false;
  void applyDisplay(bool densityChanged);
};

} // namespace margelo::nitro::runtime
