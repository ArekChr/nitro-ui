#include <NitroUIRenderer/HybridApplication.hpp>
#include <NitroUIRenderer/HybridContainerView.hpp>
#include <NitroUIRenderer/HybridWindow.hpp>
#include <NitroUIRenderer/HybridWindowScene.hpp>
#include <optional>
#include <stdexcept>

namespace margelo::nitro::renderer {

namespace {
  std::optional<Callback<HybridWindowSpecCxx(const HybridWindowSceneSpecCxx&)>> root;
}

bool HybridApplication::getSupportsShadows() {
  return false;
}

HybridContainerViewSpecCxx HybridApplication::createView() {
  return HybridContainerViewSpecCxx::fromNative(std::make_shared<HybridContainerView>());
}

HybridTextInputSpecCxx HybridApplication::createTextInput(bool) {
  throw std::runtime_error("Text input is not supported on HarmonyOS yet.");
}

void HybridApplication::registerRoot(const Callback<HybridWindowSpecCxx(const HybridWindowSceneSpecCxx&)>& onSceneCreated) {
  root = onSceneCreated;
}

void HybridApplication::reloadRuntime() {
  throw std::runtime_error("Reloading the runtime is not supported on HarmonyOS yet.");
}

std::shared_ptr<HybridWindow> HybridApplication::createWindow() {
  if (!root.has_value())
    throw std::runtime_error("Call Application.registerRoot before creating the HarmonyOS window.");
  auto scene = std::make_shared<HybridWindowScene>();
  // A copy, so the root callback may call registerRoot again while it runs.
  const auto onSceneCreated = *root;
  auto window = std::dynamic_pointer_cast<HybridWindow>(onSceneCreated.callSync(HybridWindowSceneSpecCxx::fromNative(scene)).getNativeObject());
  if (window == nullptr)
    throw std::runtime_error("Expected a HarmonyOS window.");
  scene->addWindow(HybridWindowSpecCxx::fromNative(window));
  return window;
}

void HybridApplication::clearRoot() {
  root.reset();
}

} // namespace margelo::nitro::renderer
