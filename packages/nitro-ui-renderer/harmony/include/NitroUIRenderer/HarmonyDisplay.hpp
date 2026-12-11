#pragma once

namespace margelo::nitro::renderer {
// The window size in vp and the pixels per vp, set by the runtime from ArkTS before a window is created.
struct HarmonyDisplay {
  float width = 0;
  float height = 0;
  float density = 1;
};
void setHarmonyDisplay(const HarmonyDisplay& display);
const HarmonyDisplay& harmonyDisplay();
} // namespace margelo::nitro::renderer
