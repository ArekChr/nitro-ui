#pragma once

#include <NitroUICore/HybridPlatformSpec.hpp>

namespace margelo::nitro::core {
class HybridPlatform final : public HybridPlatformSpec {
public:
  static PlatformOS getOS() {
    return PlatformOS::HARMONY;
  }
};
} // namespace margelo::nitro::core
