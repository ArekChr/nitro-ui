//
//  JSIConverter+AnyMap.cpp
//  NitroModules
//

#include <NitroModulesCxx/JSIConverter+AnyMap.hpp>

namespace margelo::nitro {

// Define these after all converter declarations are visible, including
// AnyValue's recursive arrays and maps.
AnyValue JSIConverter<AnyValue>::fromJSI(jsi::Runtime& runtime, const jsi::Value& arg) {
  return JSIConverter<AnyValue::variant>::fromJSI(runtime, arg);
}

jsi::Value JSIConverter<AnyValue>::toJSI(jsi::Runtime& runtime, const AnyValue& value) {
  return JSIConverter<AnyValue::variant>::toJSI(runtime, value);
}

bool JSIConverter<AnyValue>::canConvert(jsi::Runtime& runtime, const jsi::Value& value) {
  return JSIConverter<AnyValue::variant>::canConvert(runtime, value);
}

} // namespace margelo::nitro
