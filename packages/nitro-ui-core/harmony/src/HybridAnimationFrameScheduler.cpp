#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroModules/ThreadUtils.hpp>
#include <NitroUICore/HybridAnimationFrameScheduler.hpp>
#include <ctime>
#include <stdexcept>

namespace margelo::nitro::core {

namespace {
  constexpr char vsyncName[] = "NitroUIAnimationFrame";

  // VSync timestamps are CLOCK_MONOTONIC nanoseconds.
  long long monotonicNanoseconds() {
    timespec time{};
    clock_gettime(CLOCK_MONOTONIC, &time);
    return static_cast<long long>(time.tv_sec) * 1'000'000'000 + time.tv_nsec;
  }
} // namespace

HybridAnimationFrameScheduler::HybridAnimationFrameScheduler()
    : _vsync(OH_NativeVSync_Create(vsyncName, sizeof(vsyncName) - 1)), _origin(monotonicNanoseconds()) {
  if (_vsync == nullptr)
    throw std::runtime_error("Could not create the VSync receiver.");
}

HybridAnimationFrameScheduler::~HybridAnimationFrameScheduler() {
  OH_NativeVSync_Destroy(_vsync);
}

double HybridAnimationFrameScheduler::requestAnimationFrame(const Callback<void(double)>& callback) {
  const double id = _nextId++;
  _callbacks.emplace(id, callback);
  if (!_frameRequested) {
    // The box carries a weak reference to the VSync thread and back; a destroyed scheduler skips the frame.
    auto self = std::dynamic_pointer_cast<HybridAnimationFrameScheduler>(shared_from_this());
    auto* box = new std::weak_ptr<HybridAnimationFrameScheduler>(self);
    if (OH_NativeVSync_RequestFrame(_vsync, onVSync, box) != 0) {
      delete box;
      _callbacks.erase(id);
      throw std::runtime_error("Could not request a VSync frame.");
    }
    _frameRequested = true;
  }
  return id;
}

void HybridAnimationFrameScheduler::cancelAnimationFrame(double id) {
  _callbacks.erase(id);
}

void HybridAnimationFrameScheduler::onVSync(long long timestamp, void* data) {
  std::unique_ptr<std::weak_ptr<HybridAnimationFrameScheduler>> box(static_cast<std::weak_ptr<HybridAnimationFrameScheduler>*>(data));
  // Never lock the scheduler here: the last reference must not be released on the VSync thread.
  try {
    ThreadUtils::createUIThreadDispatcher()->runAsync([weak = std::move(*box), timestamp] {
      if (auto scheduler = weak.lock())
        scheduler->runFrame(static_cast<double>(timestamp - scheduler->_origin) / 1'000'000);
    });
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
  }
}

void HybridAnimationFrameScheduler::runFrame(double timestamp) {
  _frameRequested = false;
  // Callbacks requested during this frame run in the next one.
  auto callbacks = std::move(_callbacks);
  _callbacks.clear();
  // Through the dispatcher, so a frame that arrives while the host is inactive runs when it resumes.
  for (auto& [id, callback] : callbacks)
    callback.callAndForget(timestamp);
}

} // namespace margelo::nitro::core
