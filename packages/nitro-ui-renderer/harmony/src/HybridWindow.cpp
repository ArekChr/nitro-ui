#include <NitroUIRenderer/HarmonyDisplay.hpp>
#include <NitroUIRenderer/HybridScreen.hpp>
#include <NitroUIRenderer/HybridWindow.hpp>
#include <NitroUIRenderer/HybridWindowScene.hpp>
#include <stdexcept>

namespace margelo::nitro::renderer {

HybridWindow::HybridWindow(const HybridWindowSceneSpecCxx& scene, const HybridViewControllerSpecCxx& rootViewController)
    : _rootViewController(std::dynamic_pointer_cast<HybridViewController>(rootViewController.getNativeObject())) {
  if (_rootViewController == nullptr)
    throw std::invalid_argument("Expected a HarmonyOS view controller.");
  auto windowScene = std::dynamic_pointer_cast<HybridWindowScene>(scene.getNativeObject());
  if (windowScene == nullptr)
    throw std::invalid_argument("Expected a HarmonyOS window scene.");
  // The scene lists this window once it is owned by a shared_ptr, in HybridApplication::createWindow.
}

HybridScreenSpecCxx HybridWindow::getScreen() {
  return HybridScreenSpecCxx::fromNative(std::make_shared<HybridScreen>());
}

// The runtime attaches the window to its ContentSlot when ArkTS creates it, so it is already visible.
void HybridWindow::makeKeyAndVisible() {}

// Splash screens belong to the ArkTS ability's start window on HarmonyOS.
void HybridWindow::showSplashScreen(const std::string&) {}
void HybridWindow::hideSplashScreen() {}

void HybridWindow::attach(ArkUI_NodeContentHandle content) {
  if (_content == content)
    return;
  ArkUI_NodeHandle root = _rootViewController->rootView()->node();
  if (_content != nullptr)
    OH_ArkUI_NodeContent_RemoveNode(_content, root);
  if (OH_ArkUI_NodeContent_AddNode(content, root) != 0)
    throw std::runtime_error("Could not add the root view to the ArkTS ContentSlot.");
  _content = content;
  const auto& display = harmonyDisplay();
  resize(display.width, display.height);
}

void HybridWindow::detach() {
  if (_content == nullptr)
    return;
  OH_ArkUI_NodeContent_RemoveNode(_content, _rootViewController->rootView()->node());
  _content = nullptr;
}

void HybridWindow::setDensity(float density) {
  _rootViewController->rootView()->applyDensity(density);
}

void HybridWindow::resize(float width, float height) {
  _rootViewController->resize(width, height);
}

} // namespace margelo::nitro::renderer
