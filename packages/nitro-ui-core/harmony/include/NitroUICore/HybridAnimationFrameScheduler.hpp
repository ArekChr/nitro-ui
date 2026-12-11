#pragma once

#include <NitroUICore/HybridAnimationFrameSchedulerSpec.hpp>
#include <map>
#include <memory>
#include <native_vsync/native_vsync.h>

namespace margelo::nitro::core {
// Frames come from the display's VSync on its own thread and run the callbacks on the main thread.
class HybridAnimationFrameScheduler final : public HybridAnimationFrameSchedulerSpec {
public:
  HybridAnimationFrameScheduler();
  ~HybridAnimationFrameScheduler() override;

  double requestAnimationFrame(const Callback<void(double)>& callback) override;
  void cancelAnimationFrame(double id) override;

private:
  static void onVSync(long long timestamp, void* data);
  void runFrame(double timestamp);

  OH_NativeVSync* _vsync;
  std::map<double, Callback<void(double)>> _callbacks;
  long long _origin;
  double _nextId = 1;
  bool _frameRequested = false;
};
} // namespace margelo::nitro::core
