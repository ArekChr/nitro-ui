#pragma once

#include <NitroUICore/HybridTimersSpec.hpp>
#include <memory>
#include <unordered_map>
#include <uv.h>

namespace margelo::nitro::core {
// Timers run on the main thread's libuv loop, which is the JavaScript thread.
class HybridTimers final : public HybridTimersSpec {
public:
  HybridTimers() = default;
  ~HybridTimers() override;

  double setTimeout(const Callback<void()>& callback, double ms) override;
  void clearTimeout(double id) override;
  double setInterval(const Callback<void()>& callback, double ms) override;
  void clearInterval(double id) override;

private:
  struct Timer;
  double start(const Callback<void()>& callback, double ms, bool repeats);
  void stop(double id);
  static void fire(uv_timer_t* handle);
  static void freeTimer(uv_handle_t* handle);

  std::unordered_map<double, Timer*> _timers;
  double _nextId = 1;
};
} // namespace margelo::nitro::core
