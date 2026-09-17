//
//  JSRuntime.cpp
//  React Nitro Example
//
//  Created by Marc Rousavy on 17.09.26.
//

#include "JSRuntime.hpp"
#include "MappedFileBuffer.hpp"
#include <hermes/hermes.h>
#include <NitroModulesCxx/InstallNitro.hpp>
#include <NitroModulesAppleCxx/UIThreadDispatcher.hpp>

// This needs to be automated/code-generated
#include <ReactNitroCoreAppleCxx/ReactNitroCoreAutolinking.hpp>
#include <ReactNitroRendererAppleCxx/ReactNitroRendererAutolinking.hpp>

#include "React_Nitro_Example-Swift.h"

namespace margelo::nitro {

using namespace facebook;

JSRuntime::JSRuntime() {
  // 1. Create Hermes Runtime
  auto config = ::hermes::vm::RuntimeConfig::Builder()
    .withES6BlockScoping(true)
    .withES6Proxy(true)
    .withEnableGenerator(true)
    .withEnableAsyncGenerators(true)
    .withIntl(true)
    .withMicrotaskQueue(true)
    .build();
  _runtime = facebook::hermes::makeHermesRuntime(config);
  // 2. Install Nitro
  auto dispatcher = std::make_shared<margelo::nitro::UIThreadDispatcher>();
  margelo::nitro::install(*_runtime, dispatcher);
  // 3. Install all autolinked Hybrid Objects (TODO: Refactor to Prototype system)
  margelo::nitro::core::registerHybridObjectConstructors();
  margelo::nitro::renderer::registerHybridObjectConstructors();
}

PreparedJavaScript JSRuntime::prepareJavaScriptFromFile(swift::String filePath) {
  auto buffer = loadFile(filePath);
  auto prepared = _runtime->prepareJavaScript(buffer, filePath);
  return PreparedJavaScript(prepared);
}

void JSRuntime::runPreparedJavaScript(PreparedJavaScript preparedJS) {
  _runtime->evaluatePreparedJavaScript(preparedJS.preparedJS);
}

void JSRuntime::runJavaScriptFromFile(const swift::String& filePath) {
  auto buffer = loadFile(filePath);
  _runtime->evaluateJavaScript(buffer, filePath);
}

std::shared_ptr<jsi::Buffer> JSRuntime::loadFile(const swift::String& filePath) {
  swift::String fullFilePath = React_Nitro_Example::BundleHelper::resolveBundleFilePath(filePath);
  return std::make_shared<MappedFileBuffer>(static_cast<std::string>(fullFilePath));
}


} // namespace margelo::nitro
