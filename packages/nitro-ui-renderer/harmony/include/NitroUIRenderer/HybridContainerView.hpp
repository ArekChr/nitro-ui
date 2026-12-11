#pragma once

#include <NitroUIRenderer/HarmonyView.hpp>
#include <NitroUIRenderer/HybridContainerViewSpec.hpp>

namespace margelo::nitro::renderer {
class HybridContainerView final : public HybridContainerViewSpec, public HarmonyView {
public:
  HybridContainerView() : HarmonyView(ARKUI_NODE_STACK) {}

  void setBackgroundGradient(const LinearGradientOptions& gradient) override;
  void setBoxShadows(const std::vector<BoxShadowOptions>& shadows, const std::optional<bool>& renderEffectOnAndroid) override;
};
} // namespace margelo::nitro::renderer
