//
//  JSRuntime.hpp
//  ReactNitroRuntime
//
//  Created by Marc Rousavy on 17.09.26.
//

#pragma once

#include <NitroModulesAppleCxx/Result.hpp>
#include <jsi/jsi.h>
#include <memory>
#include <swift/bridging>
#include <variant>

namespace margelo::nitro {

using namespace facebook;

/**
 Holds prepared JS
 */
struct PreparedJavaScript {
  std::shared_ptr<const jsi::PreparedJavaScript> preparedJS;
};

// Return an owning copy across the Swift boundary instead of Result::value()'s reference.
inline PreparedJavaScript getPreparedJavaScript(const Result<PreparedJavaScript>& result) {
  return result.value();
}

/**
 Represents the result returned by a JS Runtime's evaluate JavaScript call.
 */
struct RuntimeResult {
  bool hasResult() const noexcept;
  bool hasError() const noexcept;

  std::string getResultStringified() const;
  std::string getErrorStringified() const;

  struct ValueResult {
    std::string result;
  };
  struct ErrorResult {
    std::string error;
  };

  static RuntimeResult successful(std::string result);
  static RuntimeResult error(std::string result);

private:
  RuntimeResult(std::variant<ValueResult, ErrorResult> result);

private:
  std::variant<ValueResult, ErrorResult> _result;
};

/**
 A JS Runtime exposed to Swift
 */
class JSRuntime {
public:
  JSRuntime();

  Result<PreparedJavaScript> prepareJavaScriptFromFile(const std::string& filePath);
  RuntimeResult runPreparedJavaScript(PreparedJavaScript preparedJS);
  RuntimeResult runJavaScriptFromFile(const std::string& filePath);

private:
  static std::shared_ptr<jsi::Buffer> loadFile(const std::string& filePath);

private:
  std::unique_ptr<jsi::Runtime> _runtime;
} SWIFT_NONCOPYABLE;

} // namespace margelo::nitro
