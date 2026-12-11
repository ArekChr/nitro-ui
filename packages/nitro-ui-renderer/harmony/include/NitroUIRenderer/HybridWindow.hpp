#pragma once

#include <NitroUIRenderer/HybridViewController.hpp>
#include <NitroUIRenderer/HybridViewControllerSpecCxx.hpp>
#include <NitroUIRenderer/HybridWindowSceneSpecCxx.hpp>
#include <NitroUIRenderer/HybridWindowSpec.hpp>
#include <arkui/native_node.h>
#include <memory>

namespace margelo::nitro::renderer {
// Shows its root view controller's view in the ArkTS ContentSlot the runtime attaches it to.
class HybridWindow final : public HybridWindowSpec {
public:
  HybridWindow(const HybridWindowSceneSpecCxx& scene, const HybridViewControllerSpecCxx& rootViewController);

  HybridScreenSpecCxx getScreen() override;
  void makeKeyAndVisible() override;
  void showSplashScreen(const std::string& resourceName) override;
  void hideSplashScreen() override;

  void attach(ArkUI_NodeContentHandle content);
  // ArkTS must call this before its NodeContent goes away: the window keeps only a raw handle to it.
  void detach();
  // Updates the layout scale and text of every view in the window after the display density changed.
  void setDensity(float density);
  void resize(float width, float height);

private:
  std::shared_ptr<HybridViewController> _rootViewController;
  ArkUI_NodeContentHandle _content = nullptr;
};
} // namespace margelo::nitro::renderer
