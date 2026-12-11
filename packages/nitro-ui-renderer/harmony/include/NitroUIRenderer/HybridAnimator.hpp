#pragma once

#include <NitroUIRenderer/HybridAnimatorSpec.hpp>

namespace margelo::nitro::renderer {
// Returned by View.animate, which applies changes at once on HarmonyOS; there is nothing left to run.
class HybridAnimator final : public HybridAnimatorSpec {
public:
  void startAnimation(const std::optional<double>&) override {}
  void pauseAnimation() override {}
  void stopAnimation(const std::optional<bool>&) override {}
};
} // namespace margelo::nitro::renderer
