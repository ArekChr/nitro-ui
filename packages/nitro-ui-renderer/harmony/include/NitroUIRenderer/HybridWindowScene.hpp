#pragma once

#include <NitroUIRenderer/HybridWindowSceneSpec.hpp>
#include <NitroUIRenderer/HybridWindowSpecCxx.hpp>
#include <vector>

namespace margelo::nitro::renderer {
class HybridWindowScene final : public HybridWindowSceneSpec {
public:
  std::vector<HybridWindowSpecCxx> getWindows() override {
    return _windows;
  }
  void addWindow(const HybridWindowSpecCxx& window) {
    _windows.push_back(window);
  }

private:
  std::vector<HybridWindowSpecCxx> _windows;
};
} // namespace margelo::nitro::renderer
