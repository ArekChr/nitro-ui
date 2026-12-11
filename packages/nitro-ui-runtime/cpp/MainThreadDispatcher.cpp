#include "MainThreadDispatcher.hpp"
#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroModules/NitroDefines.hpp>
#include <NitroModules/ThreadUtils.hpp>
#include <cassert>
#include <stdexcept>
#include <thread>

namespace margelo::nitro::runtime {

// Initialized when the host creates its first runtime on its main thread.
static const std::thread::id& runtimeThread() {
  static const auto thread = std::this_thread::get_id();
  return thread;
}

MainThreadDispatcher::MainThreadDispatcher(jsi::Runtime& runtime)
    : _uiDispatcher(ThreadUtils::createUIThreadDispatcher()), _runtime(&runtime) {
  runtimeThread();
}

bool MainThreadDispatcher::isOnDispatcher() {
  return std::this_thread::get_id() == runtimeThread();
}

jsi::Runtime& MainThreadDispatcher::getRuntime() {
#ifdef NITRO_DEBUG
  assert(isOnDispatcher());
#endif
  if (_runtime == nullptr)
    throw std::runtime_error("Cannot enter a destroyed JS runtime.");
  return *_runtime;
}

void MainThreadDispatcher::runSync(std::function<void()>&& function) {
  if (isOnDispatcher()) {
    if (!_active)
      throw std::runtime_error("The host is detached from its runtime.");
    withJSEntry(getRuntime(), std::move(function));
    return;
  }
  auto dispatcher = shared_from_this();
  _uiDispatcher->runSync([dispatcher, task = std::move(function)]() mutable {
    if (!dispatcher->_active)
      throw std::runtime_error("The host is detached from its runtime.");
    dispatcher->withJSEntry(dispatcher->getRuntime(), std::move(task));
  });
}

void MainThreadDispatcher::runAsync(std::function<void()>&& function) {
  auto weak = weak_from_this();
  _uiDispatcher->runAsync([weak, task = std::move(function)]() mutable {
    auto dispatcher = weak.lock();
    if (dispatcher == nullptr || dispatcher->_runtime == nullptr)
      return;
    if (!dispatcher->_active) {
      dispatcher->_pending.push_back(std::move(task));
      return;
    }
    try {
      dispatcher->withJSEntry(*dispatcher->_runtime, std::move(task));
    } catch (...) {
      GlobalErrorHandler::reportError(ErrorSource::JSCallback, std::current_exception());
    }
  });
}

void MainThreadDispatcher::enterJS(jsi::Runtime& runtime) {
  if (!_active)
    throw std::runtime_error("The host is detached from its runtime.");
#ifdef NITRO_DEBUG
  assert(isOnDispatcher() && &runtime == _runtime);
#endif
  ++_entryDepth;
}

void MainThreadDispatcher::leaveJS(jsi::Runtime& runtime) noexcept {
#ifdef NITRO_DEBUG
  assert(isOnDispatcher() && &runtime == _runtime && _entryDepth > 0);
#endif
  if (_entryDepth == 1)
    drainMicrotasks(runtime);
  --_entryDepth;
}

void MainThreadDispatcher::invalidate() noexcept {
#ifdef NITRO_DEBUG
  assert(isOnDispatcher() && _entryDepth == 0);
#endif
  _pending.clear();
  _runtime = nullptr;
}

void MainThreadDispatcher::setActive(bool active) {
#ifdef NITRO_DEBUG
  assert(isOnDispatcher() && _entryDepth == 0);
#endif
  _active = active;
  if (active) {
    auto pending = std::move(_pending);
    _pending.clear();
    for (auto& task : pending)
      runAsync(std::move(task));
  }
}

void MainThreadDispatcher::drainMicrotasks(jsi::Runtime& runtime) noexcept {
  for (int attempt = 0; attempt < 255; ++attempt) {
    try {
      if (runtime.drainMicrotasks())
        return;
    } catch (...) {
      GlobalErrorHandler::reportError(ErrorSource::Microtask, std::current_exception());
    }
  }
  auto error = std::make_exception_ptr(std::runtime_error("Stopped draining microtasks after 255 attempts."));
  GlobalErrorHandler::reportError(ErrorSource::Microtask, error);
}
} // namespace margelo::nitro::runtime
