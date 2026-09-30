//
// Created by Marc Rousavy on 21.02.24.
//

#pragma once

// The callback headers also include JSIConverter.hpp before defining these types.
namespace margelo::nitro {
template <typename Signature>
class InlineCallback;
template <typename Signature>
class Callback;
} // namespace margelo::nitro

#include <NitroModulesCxx/Callback.hpp>
#include <NitroModulesCxx/Dispatcher.hpp>
#include <NitroModulesCxx/InlineCallback.hpp>
#include <NitroModulesCxx/JSICache.hpp>
#include <NitroModulesCxx/JSIConverter.hpp>
#include <NitroModulesCxx/PromiseType.hpp>
#include <NitroModulesCxx/PropNameIDCache.hpp>
#include <functional>
#include <jsi/jsi.h>
#include <string>
#include <type_traits>
#include <utility>

namespace margelo::nitro {

using namespace facebook;

// Calling a decoded JS function encodes its arguments and decodes its result.
template <typename R, typename... Args>
concept JSICallbackDecodable = (JSIEncodable<Args> && ...) && (std::is_void_v<R> || JSIDecodable<R>);

// Callback::callSync also instantiates its JS implementation when wrapping a native callback.
template <typename R, typename... Args>
concept JSICallbackEncodable =
    JSICallbackDecodable<R, Args...> && (JSIDecodable<std::decay_t<Args>> && ...) && (std::is_void_v<R> || JSIEncodable<R>);

// [](Args...) -> T {} <> (Args...) => T
template <typename R, typename... Args>
struct JSIConverter<InlineCallback<R(Args...)>> final {
  // TODO: Implement `InlineCallback` caching via `jsi::NativeState` on the JS object?
  //       In fromJSI() we can try unwrapping JSCallback from the JS Object's NativeState
  //       In toJSI() we can pass a JSI Function directly to JS instead of wrapping it in a jsi::HostFunction

  static inline InlineCallback<R(Args...)> fromJSI(jsi::Runtime& runtime, const jsi::Value& arg)
    requires JSICallbackDecodable<R, Args...>
  {
    jsi::Function function = arg.asObject(runtime).asFunction(runtime);
    return InlineCallback<R(Args...)>::make(runtime, std::move(function));
  }

  static inline jsi::Value toJSI(jsi::Runtime& runtime, const InlineCallback<R(Args...)>& callback)
    requires JSICallbackEncodable<R, Args...>
  {
    Callback<R(Args...)> escaped = callback.escape();
    return JSIConverter<Callback<R(Args...)>>::toJSI(runtime, std::move(escaped));
  }

  static inline bool canConvert(jsi::Runtime& runtime, const jsi::Value& value) {
    if (value.isObject()) {
      jsi::Object object = value.getObject(runtime);
      return object.isFunction(runtime);
    }
    return false;
  }

private:
};












// [](Args...) -> T {} <> (Args...) => T
template <typename R, typename... Args>
struct JSIConverter<Callback<R(Args...)>> final {
  // TODO: Implement `Callback` caching via `jsi::NativeState` on the JS object?
  //       In fromJSI() we can try unwrapping JSCallback from the JS Object's NativeState
  //       In toJSI() we can pass a JSI Function directly to JS instead of wrapping it in a jsi::HostFunction

  static inline Callback<R(Args...)> fromJSI(jsi::Runtime& runtime, const jsi::Value& arg)
    requires JSICallbackDecodable<R, Args...>
  {
    InlineCallback<R(Args...)> callback = JSIConverter<InlineCallback<R(Args...)>>::fromJSI(runtime, arg);
    return std::move(callback).escape();
  }

  static inline jsi::Value toJSI(jsi::Runtime& runtime, Callback<R(Args...)>&& callback)
    requires JSICallbackEncodable<R, Args...>
  {
    jsi::HostFunctionType jsFunction = [callback = std::move(callback)](jsi::Runtime& runtime,  //
                                                                        const jsi::Value&,      //
                                                                        const jsi::Value* args, //
                                                                        size_t count) -> jsi::Value {
      // TODO: If `JSCallback` holds a JSImpl, we can call that directly,
      //       otherwise this goes a full roundtrip through the `JSIConverter`.
      if (count != sizeof...(Args)) [[unlikely]] {
        throw jsi::JSError(runtime, "Function expected " + std::to_string(sizeof...(Args)) + " arguments, but received " +
                                        std::to_string(count) + "!");
      }
      return callCallback(runtime, callback, args, std::index_sequence_for<Args...>{});
    };
    return jsi::Function::createFromHostFunction(runtime,                                       //
                                                 PropNameIDCache::get(runtime, "hostFunction"), //
                                                 sizeof...(Args),                               //
                                                 std::move(jsFunction));
  }

  static inline jsi::Value toJSI(jsi::Runtime& runtime, const Callback<R(Args...)>& function)
    requires JSICallbackEncodable<R, Args...>
  {
    Callback<R(Args...)> copy = function;
    return toJSI(runtime, std::move(copy));
  }

  static inline bool canConvert(jsi::Runtime& runtime, const jsi::Value& value) {
    if (value.isObject()) {
      jsi::Object object = value.getObject(runtime);
      return object.isFunction(runtime);
    }
    return false;
  }

private:
  template <size_t... Is>
  static inline jsi::Value callCallback(jsi::Runtime& runtime,
                                        const Callback<R(Args...)>& callback,
                                        const jsi::Value* args,
                                        std::index_sequence<Is...>) {
    // TODO: `callSync(..)` only works if this is the same JS Runtime the Callback was created on.
    //       We should add code to verify that `runtime == callback.runtime`, otherwise we would need `callAsync(..)`
    if constexpr (std::is_void_v<R>) {
      callback.callSync(JSIConverter<std::decay_t<Args>>::fromJSI(runtime, args[Is])...);
      return jsi::Value::undefined();
    } else {
      R result = callback.callSync(JSIConverter<std::decay_t<Args>>::fromJSI(runtime, args[Is])...);
      return JSIConverter<std::decay_t<R>>::toJSI(runtime, std::forward<R>(result));
    }
  }
};


// [](Args...) -> T {} <> (Args...) => T
template <typename R, typename... Args>
struct JSIConverter<std::function<R(Args...)>> final {
  // Decoded void and Promise-returning JS functions are dispatched asynchronously.
  inline static constexpr bool isAsync = is_promise_v<R> || std::is_void_v<R>;
  // Promise<T> -> T
  using ActualR = std::conditional_t<isAsync, promise_type_v<R>, R>;

  static inline std::function<R(Args...)> fromJSI(jsi::Runtime& runtime, const jsi::Value& arg)
    requires JSICallbackDecodable<ActualR, Args...>
  {
    // TODO: Avoid escaping here for a proper local implementation
    auto callback = JSIConverter<Callback<ActualR(Args...)>>::fromJSI(runtime, arg);
    return [callback = std::move(callback)](Args&&... args) -> auto {
      if constexpr (std::is_void_v<R>) {
        callback.callAndForget(std::forward<Args>(args)...);
      } else if constexpr (isAsync) {
        return callback.callAsync(std::forward<Args>(args)...);
      } else {
        return callback.callSync(std::forward<Args>(args)...);
      }
    };
  }

  static inline jsi::Value toJSI(jsi::Runtime& runtime, std::function<R(Args...)>&& function,
                                 const std::string& functionName = "hostFunction")
    requires((JSIDecodable<std::decay_t<Args>> && ...) && (std::is_void_v<R> || JSIEncodable<R>))
  {
    jsi::HostFunctionType jsFunction = [function = std::move(function)](jsi::Runtime& runtime, const jsi::Value&, const jsi::Value* args,
                                                                        size_t count) -> jsi::Value {
      if (count != sizeof...(Args)) [[unlikely]] {
        throw jsi::JSError(runtime, "Function expected " + std::to_string(sizeof...(Args)) + " arguments, but received " +
                                        std::to_string(count) + "!");
      }
      return callFunction(runtime, function, args, std::index_sequence_for<Args...>{});
    };
    return jsi::Function::createFromHostFunction(runtime, PropNameIDCache::get(runtime, functionName), sizeof...(Args),
                                                 std::move(jsFunction));
  }

  static inline jsi::Value toJSI(jsi::Runtime& runtime, const std::function<R(Args...)>& function,
                                 const std::string& functionName = "hostFunction")
    requires((JSIDecodable<std::decay_t<Args>> && ...) && (std::is_void_v<R> || JSIEncodable<R>))
  {
    std::function<R(Args...)> copy = function;
    return toJSI(runtime, std::move(copy), functionName);
  }

  static inline bool canConvert(jsi::Runtime& runtime, const jsi::Value& value) {
    return JSIConverter<Callback<R(Args...)>>::canConvert(runtime, value);
  }

private:
  template <size_t... Is>
  static inline jsi::Value callFunction(jsi::Runtime& runtime, const std::function<R(Args...)>& function, const jsi::Value* args,
                                        std::index_sequence<Is...>) {
    if constexpr (std::is_void_v<R>) {
      function(JSIConverter<std::decay_t<Args>>::fromJSI(runtime, args[Is])...);
      return jsi::Value::undefined();
    } else {
      R result = function(JSIConverter<std::decay_t<Args>>::fromJSI(runtime, args[Is])...);
      return JSIConverter<std::remove_cvref_t<R>>::toJSI(runtime, std::forward<R>(result));
    }
  }
};

} // namespace margelo::nitro
