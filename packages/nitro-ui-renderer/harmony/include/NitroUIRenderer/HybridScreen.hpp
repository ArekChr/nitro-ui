#pragma once

#include <NitroUIRenderer/HarmonyDisplay.hpp>
#include <NitroUIRenderer/HybridScreenSpec.hpp>

namespace margelo::nitro::renderer {
class HybridScreen final : public HybridScreenSpec {
public:
  Size getSize() override {
    const auto& display = harmonyDisplay();
    return Size(display.width, display.height);
  }
  double getDisplayScale() override {
    return harmonyDisplay().density;
  }
  double getBrightness() override {
    return 1;
  }
};
} // namespace margelo::nitro::renderer
