#include <NitroUICore/HarmonyMainLoop.hpp>
#include <NitroUICore/HybridTimers.hpp>
#include <algorithm>
#include <cmath>

namespace margelo::nitro::core {

struct HybridTimers::Timer {
  uv_timer_t handle{};
  HybridTimers* owner;
  double id;
  bool repeats;
  Callback<void()> callback;
};

HybridTimers::~HybridTimers() {
  for (auto& [id, timer] : _timers) {
    timer->owner = nullptr;
    uv_timer_stop(&timer->handle);
    uv_close(reinterpret_cast<uv_handle_t*>(&timer->handle), freeTimer);
  }
}

double HybridTimers::setTimeout(const Callback<void()>& callback, double ms) {
  return start(callback, ms, false);
}

void HybridTimers::clearTimeout(double id) {
  stop(id);
}

double HybridTimers::setInterval(const Callback<void()>& callback, double ms) {
  return start(callback, ms, true);
}

void HybridTimers::clearInterval(double id) {
  stop(id);
}

double HybridTimers::start(const Callback<void()>& callback, double ms, bool repeats) {
  const double id = _nextId++;
  auto* timer = new Timer{.owner = this, .id = id, .repeats = repeats, .callback = callback};
  timer->handle.data = timer;
  uv_loop_t* loop = harmonyMainLoop();
  uv_timer_init(loop, &timer->handle);
  // The loop caches its clock per iteration; a long JS task would make the timer fire early.
  uv_update_time(loop);
  // Like Android, delays past the 32-bit range or not finite run as soon as possible.
  const bool valid = std::isfinite(ms) && ms > 0 && ms <= 2147483647.0;
  const auto delay = valid ? static_cast<uint64_t>(ms) : 0;
  uv_timer_start(&timer->handle, fire, delay, repeats ? std::max<uint64_t>(delay, 1) : 0);
  _timers.emplace(id, timer);
  return id;
}

void HybridTimers::stop(double id) {
  auto entry = _timers.find(id);
  if (entry == _timers.end())
    return;
  Timer* timer = entry->second;
  _timers.erase(entry);
  timer->owner = nullptr;
  uv_timer_stop(&timer->handle);
  uv_close(reinterpret_cast<uv_handle_t*>(&timer->handle), freeTimer);
}

void HybridTimers::fire(uv_timer_t* handle) {
  auto* timer = static_cast<Timer*>(handle->data);
  // Copy what the call needs: the callback may clear this timer, which frees it.
  auto callback = timer->callback;
  HybridTimers* owner = timer->owner;
  if (owner != nullptr && !timer->repeats)
    owner->stop(timer->id);
  // Through the dispatcher, so a timer that fires while the host is inactive runs when it resumes.
  callback.callAndForget();
}

void HybridTimers::freeTimer(uv_handle_t* handle) {
  delete static_cast<Timer*>(handle->data);
}

} // namespace margelo::nitro::core
