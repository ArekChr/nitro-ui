#include <NitroUIRenderer/HybridContainerView.hpp>
#include <stdexcept>

namespace margelo::nitro::renderer {
void HybridContainerView::setBackgroundGradient(const LinearGradientOptions&) {
  throw std::runtime_error("Background gradients are not supported on HarmonyOS yet.");
}
// Application.supportsShadows is false on HarmonyOS, so callers check before setting shadows.
void HybridContainerView::setBoxShadows(const std::vector<BoxShadowOptions>&, const std::optional<bool>&) {
  throw std::runtime_error("Box shadows are not supported on HarmonyOS yet.");
}
} // namespace margelo::nitro::renderer
