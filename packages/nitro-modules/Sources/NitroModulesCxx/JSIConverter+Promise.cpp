//
//  JSIConverter+Promise.cpp
//  NitroModules
//
//  Created by Marc Rousavy on 29.09.26.
//

#include <NitroModulesCxx/JSIConverter+Promise.hpp>

namespace margelo::nitro {
jsi::Function createJSIPromiseRejectCallback(jsi::Runtime& runtime, std::function<void(std::exception_ptr)>&& reject) {
  return jsi::Function::createFromHostFunction(
      runtime, PropNameIDCache::get(runtime, "catch"), 1,
      [reject = std::move(reject)](jsi::Runtime& runtime, const jsi::Value&, const jsi::Value* args, size_t) -> jsi::Value {
        reject(JSIConverter<std::exception_ptr>::fromJSI(runtime, args[0]));
        return jsi::Value::undefined();
      });
}

jsi::Value createRejectedJSIPromise(jsi::Runtime& runtime, const std::exception_ptr& error) {
  return CommonGlobals::Promise::rejected(runtime, JSIConverter<std::exception_ptr>::toJSI(runtime, error));
}

std::function<void(std::exception_ptr)> fromJSIPromiseRejectCallback(jsi::Runtime& runtime, const jsi::Value& value) {
  return JSIConverter<std::function<void(std::exception_ptr)>>::fromJSI(runtime, value);
}

  Promise<void> JSIConverter<Promise<void>>::fromJSI(jsi::Runtime& runtime, const jsi::Value& value) {
    // Create new Promise and prepare onResolved / onRejected callbacks
    auto promise = Promise<void>::pending();
    auto thenCallback = jsi::Function::createFromHostFunction(runtime,
                                                              PropNameIDCache::get(runtime, "then"),
                                                              1,
                                                              [promise](jsi::Runtime&,
                                                                        const jsi::Value&,
                                                                        const jsi::Value*,
                                                                        size_t) -> jsi::Value {
      promise.resolve();
      return jsi::Value::undefined();
    });
    auto catchCallback =
        createJSIPromiseRejectCallback(runtime, [promise](std::exception_ptr error) { promise.reject(std::move(error)); });

    // Chain .then listeners on JS Promise (onResolved and onRejected)
    jsi::Object jsPromise = value.asObject(runtime);
    jsi::Function thenFn = jsPromise.getProperty(runtime, PropNameIDCache::get(runtime, "then")).asObject(runtime).getFunction(runtime);
    thenFn.callWithThis(runtime, jsPromise, thenCallback, catchCallback);

    return promise;
  }

  jsi::Value JSIConverter<Promise<void>>::toJSI(jsi::Runtime& runtime, const Promise<void>& promise) {
    if (promise.isResolved()) {
      // Already resolved!
      return CommonGlobals::Promise::resolved(runtime);
    } else if (const std::exception_ptr* error = promise.getErrorOrNull()) {
      // Already rejected!
      return createRejectedJSIPromise(runtime, *error);
    } else {
      // Still pending.
      jsi::HostFunctionType executor = [promise](jsi::Runtime& runtime, const jsi::Value&, const jsi::Value* arguments,
                                                 size_t) -> jsi::Value {
        // Add resolver listener
        auto resolver = JSIConverter<std::function<void()>>::fromJSI(runtime, arguments[0]);
        promise.addOnResolvedListener(std::move(resolver));
        // Add rejecter listener
        auto rejecter = fromJSIPromiseRejectCallback(runtime, arguments[1]);
        promise.addOnRejectedListener(std::move(rejecter));

        return jsi::Value::undefined();
      };
      return CommonGlobals::Promise::callConstructor(runtime, std::move(executor));
    }
  }

  bool JSIConverter<Promise<void>>::canConvert(jsi::Runtime& runtime, const jsi::Value& value) {
    if (!value.isObject()) {
      return false;
    }
    jsi::Object object = value.getObject(runtime);
    return CommonGlobals::Promise::isInstanceOf(runtime, object);
  }
}
