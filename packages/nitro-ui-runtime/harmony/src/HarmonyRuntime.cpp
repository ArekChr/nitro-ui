#include <utility>
#include "HarmonyRuntime.hpp"
#include "MappedFileBuffer.hpp"
#include "RawFileBuffer.hpp"
#include <NitroModules/InstallNitro.hpp>
#include <NitroUILayout/InstallHermesBindings.hpp>
#include <NitroUIRenderer/HybridApplication.hpp>
#include <NitroUIRenderer/HybridWindow.hpp>
#include <jsi/instrumentation.h>

namespace margelo::nitro::runtime {

HarmonyRuntime::HarmonyRuntime() {
  auto config = ::hermes::vm::RuntimeConfig::Builder()
                    .withES6BlockScoping(true)
                    .withES6Proxy(true)
                    .withEnableGenerator(true)
                    .withEnableAsyncGenerators(true)
                    .withMicrotaskQueue(true)
                    .build();
  _runtime = facebook::hermes::makeHermesRuntime(config);
  _dispatcher = std::make_shared<MainThreadDispatcher>(*_runtime);
  try {
    _dispatcher->withJSEntry(*_runtime, [&] {
      layout::installHermesBindings(*_runtime);
      install(*_runtime, _dispatcher);
    });
  } catch (...) {
    _dispatcher->invalidate();
    throw;
  }
}

HarmonyRuntime::~HarmonyRuntime() {
  // The window's listeners and the registered root hold JS functions, which must go before the VM.
  _window.reset();
  renderer::HybridApplication::clearRoot();
  _dispatcher->invalidate();
}

void HarmonyRuntime::attachWindow(ArkUI_NodeContentHandle content, const renderer::HarmonyDisplay& display) {
  renderer::setHarmonyDisplay(display);
  _dispatcher->withJSEntry(*_runtime, [&] {
    if (_window == nullptr)
      _window = renderer::HybridApplication::createWindow();
    _window->attach(content);
  });
}

void HarmonyRuntime::resize(const renderer::HarmonyDisplay& display) {
  const float previousDensity = renderer::harmonyDisplay().density;
  renderer::setHarmonyDisplay(display);
  if (_window == nullptr)
    return;
  if (!_active) {
    // JS cannot run while the host is inactive; the latest size is applied when it resumes.
    _resizePending = true;
    _densityChangedWhileInactive |= previousDensity != display.density;
    return;
  }
  applyDisplay(previousDensity != display.density);
}

void HarmonyRuntime::applyDisplay(bool densityChanged) {
  const auto& display = renderer::harmonyDisplay();
  _dispatcher->withJSEntry(*_runtime, [&] {
    if (densityChanged)
      _window->setDensity(display.density);
    _window->resize(display.width, display.height);
  });
}

void HarmonyRuntime::detachWindow() {
  if (_window != nullptr)
    _window->detach();
}

std::string HarmonyRuntime::evaluateFile(const std::string& path, const std::string& sourceURL) {
  return evaluate(std::make_shared<MappedFileBuffer>(path), sourceURL);
}

std::string HarmonyRuntime::evaluateRawFile(const NativeResourceManager* manager, const std::string& name) {
  return evaluate(std::make_shared<RawFileBuffer>(manager, name), name);
}

std::string HarmonyRuntime::evaluate(const std::shared_ptr<const facebook::jsi::Buffer>& source,
                                     const std::string& sourceURL) {
  return _dispatcher->withJSEntry(*_runtime, [&] {
    auto result = _runtime->evaluateJavaScript(source, sourceURL);
    return result.toString(*_runtime).utf8(*_runtime);
  });
}

void HarmonyRuntime::setActive(bool active) {
  _active = active;
  _dispatcher->setActive(active);
  if (active && _resizePending && _window != nullptr) {
    _resizePending = false;
    applyDisplay(std::exchange(_densityChangedWhileInactive, false));
  }
}

void HarmonyRuntime::handleMemoryPressure() {
  _dispatcher->runAsync([runtime = _runtime.get()] { runtime->instrumentation().collectGarbage("memory-pressure"); });
}

} // namespace margelo::nitro::runtime
