#include "HarmonyRuntime.hpp"
#include "MappedFileBuffer.hpp"
#include "RawFileBuffer.hpp"
#include <NitroModules/InstallNitro.hpp>
#include <NitroUILayout/InstallHermesBindings.hpp>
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
  _dispatcher->invalidate();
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
  _dispatcher->setActive(active);
}

void HarmonyRuntime::handleMemoryPressure() {
  _dispatcher->runAsync([runtime = _runtime.get()] { runtime->instrumentation().collectGarbage("memory-pressure"); });
}

} // namespace margelo::nitro::runtime
