//
//  JSRuntime.hpp
//  React Nitro Example
//
//  Created by Marc Rousavy on 17.09.26.
//

#pragma once

#include <jsi/jsi.h>
#include <memory>
#include <swift/bridging>

namespace swift {
class String;
} // namespace swift

namespace margelo::nitro {

using namespace facebook;

/**
 Holds prepared JS
 */
struct PreparedJavaScript {
  std::shared_ptr<const jsi::PreparedJavaScript> preparedJS;
};

/**
 A JS Runtime exposed to Swift
 */
class JSRuntime {
public:
  JSRuntime();
  
  PreparedJavaScript prepareJavaScriptFromFile(swift::String filePath);
  
  void runPreparedJavaScript(PreparedJavaScript preparedJS);
  void runJavaScriptFromFile(const swift::String& filePath);
  
private:
  static std::shared_ptr<jsi::Buffer> loadFile(const swift::String& filePath);
  
private:
  std::unique_ptr<jsi::Runtime> _runtime;
} SWIFT_NONCOPYABLE;

} // namespace margelo::nitro
