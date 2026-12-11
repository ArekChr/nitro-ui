#include <NitroUIRenderer/HarmonyDisplay.hpp>

namespace margelo::nitro::renderer {
namespace {
  HarmonyDisplay current;
}
void setHarmonyDisplay(const HarmonyDisplay& display) {
  current = display;
}
const HarmonyDisplay& harmonyDisplay() {
  return current;
}
} // namespace margelo::nitro::renderer
