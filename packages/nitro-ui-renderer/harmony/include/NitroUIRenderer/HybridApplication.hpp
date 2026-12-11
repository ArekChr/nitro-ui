#pragma once

#include <NitroUIRenderer/HybridApplicationSpec.hpp>
#include <NitroUIRenderer/HybridContainerViewSpecCxx.hpp>
#include <NitroUIRenderer/HybridTextInputSpecCxx.hpp>
#include <NitroUIRenderer/HybridWindowSceneSpecCxx.hpp>
#include <NitroUIRenderer/HybridWindowSpecCxx.hpp>
#include <memory>

namespace margelo::nitro::renderer {
class HybridWindow;

class HybridApplication final : public HybridApplicationSpec {
public:
  static bool getSupportsShadows();
  static HybridContainerViewSpecCxx createView();
  static HybridTextInputSpecCxx createTextInput(bool multiline);
  static void registerRoot(const Callback<HybridWindowSpecCxx(const HybridWindowSceneSpecCxx&)>& onSceneCreated);
  static void reloadRuntime();

  // Asks the registered root for a window in a new scene. Runs on the JS thread inside a JS entry.
  static std::shared_ptr<HybridWindow> createWindow();
  // Drops the root callback before its runtime goes away.
  static void clearRoot();
};
} // namespace margelo::nitro::renderer
