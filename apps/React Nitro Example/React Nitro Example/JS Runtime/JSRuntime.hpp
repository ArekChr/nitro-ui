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

class PreparedJavaScript final { };

class JSRuntime final {
public:
  JSRuntime();
  JSRuntime(const JSRuntime&) = delete;
  JSRuntime(JSRuntime&&) = delete;
  ~JSRuntime();
  
  PreparedJavaScript loadJavaScriptFromFile(const swift::String& filePath);
  
private:
  static std::shared_ptr<jsi::StringBuffer> loadFile(const swift::String& filePath);
  
private:
  std::unique_ptr<jsi::Runtime> _runtime;
} SWIFT_NONCOPYABLE;

} // namespace margelo::nitro
