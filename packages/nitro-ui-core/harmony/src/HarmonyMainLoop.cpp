#include <NitroUICore/HarmonyMainLoop.hpp>
#include <stdexcept>

namespace margelo::nitro::core {
namespace {
  uv_loop_t* mainLoop = nullptr;
}
void setHarmonyMainLoop(uv_loop_t* loop) {
  mainLoop = loop;
}
uv_loop_t* harmonyMainLoop() {
  if (mainLoop == nullptr)
    throw std::runtime_error("The HarmonyOS main loop is not set.");
  return mainLoop;
}
} // namespace margelo::nitro::core
