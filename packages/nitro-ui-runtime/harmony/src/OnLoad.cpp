#include "HarmonyRuntime.hpp"
#include <NitroModules/NitroHarmony.hpp>
#include <NitroUICore/HarmonyMainLoop.hpp>
#include <NitroUICore/private/NitroUICoreOnLoad.hpp>
#include <NitroUIRenderer/private/NitroUIRendererOnLoad.hpp>
#include <arkui/native_node_napi.h>
#include <cmath>
#include <exception>
#include <iterator>
#include <napi/native_api.h>
#include <rawfile/raw_file_manager.h>
#include <string>

// ArkTS loads this as `import nitroUI from 'libNitroUIRuntime.so'` and creates `new nitroUI.JSRuntime()`
// on its main thread, which becomes the thread every Nitro UI dispatcher posts to.
namespace {
using margelo::nitro::runtime::HarmonyRuntime;

template <size_t Count>
bool readArguments(napi_env env, napi_callback_info info, napi_value (&arguments)[Count], napi_value* self) {
  size_t count = Count;
  if (napi_get_cb_info(env, info, &count, arguments, self, nullptr) != napi_ok)
    return false;
  if (count < Count) {
    napi_throw_type_error(env, nullptr, "Missing arguments.");
    return false;
  }
  return true;
}

bool readString(napi_env env, napi_value value, std::string& result) {
  size_t length = 0;
  if (napi_get_value_string_utf8(env, value, nullptr, 0, &length) != napi_ok) {
    napi_throw_type_error(env, nullptr, "Expected a string.");
    return false;
  }
  result.resize(length);
  if (napi_get_value_string_utf8(env, value, result.data(), length + 1, &length) != napi_ok) {
    napi_throw_error(env, nullptr, "Could not read a string.");
    return false;
  }
  return true;
}

HarmonyRuntime* unwrap(napi_env env, napi_value self) {
  void* runtime = nullptr;
  if (napi_unwrap(env, self, &runtime) != napi_ok || runtime == nullptr) {
    napi_throw_error(env, nullptr, "The JS runtime was destroyed.");
    return nullptr;
  }
  return static_cast<HarmonyRuntime*>(runtime);
}

void throwCurrentException(napi_env env) {
  try {
    throw;
  } catch (const std::exception& error) {
    napi_throw_error(env, nullptr, error.what());
  } catch (...) {
    napi_throw_error(env, nullptr, "Unknown native error.");
  }
}

napi_value makeString(napi_env env, const std::string& value) {
  napi_value result = nullptr;
  napi_create_string_utf8(env, value.c_str(), value.size(), &result);
  return result;
}

void finalize(napi_env, void* runtime, void*) {
  delete static_cast<HarmonyRuntime*>(runtime);
}

napi_value construct(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  napi_value target = nullptr;
  if (napi_get_cb_info(env, info, nullptr, nullptr, &self, nullptr) != napi_ok ||
      napi_get_new_target(env, info, &target) != napi_ok)
    return nullptr;
  if (target == nullptr) {
    napi_throw_type_error(env, nullptr, "JSRuntime must be created with new.");
    return nullptr;
  }
  try {
    margelo::nitro::harmony::initializeUIThread(env);
    uv_loop_t* loop = nullptr;
    if (napi_get_uv_event_loop(env, &loop) != napi_ok || loop == nullptr) {
      napi_throw_error(env, nullptr, "Could not get the main thread's event loop.");
      return nullptr;
    }
    margelo::nitro::core::setHarmonyMainLoop(loop);
    auto* runtime = new HarmonyRuntime();
    if (napi_wrap(env, self, runtime, finalize, nullptr, nullptr) != napi_ok) {
      delete runtime;
      napi_throw_error(env, nullptr, "Could not attach the JS runtime.");
      return nullptr;
    }
  } catch (...) {
    throwCurrentException(env);
    return nullptr;
  }
  return self;
}

napi_value evaluateFile(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  napi_value arguments[2];
  std::string path;
  std::string sourceURL;
  if (!readArguments(env, info, arguments, &self) || !readString(env, arguments[0], path) ||
      !readString(env, arguments[1], sourceURL))
    return nullptr;
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  try {
    return makeString(env, runtime->evaluateFile(path, sourceURL));
  } catch (...) {
    throwCurrentException(env);
    return nullptr;
  }
}

napi_value evaluateRawFile(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  napi_value arguments[2];
  std::string name;
  if (!readArguments(env, info, arguments, &self) || !readString(env, arguments[1], name))
    return nullptr;
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  NativeResourceManager* manager = OH_ResourceManager_InitNativeResourceManager(env, arguments[0]);
  if (manager == nullptr) {
    napi_throw_type_error(env, nullptr, "Expected a resource manager.");
    return nullptr;
  }
  try {
    auto result = runtime->evaluateRawFile(manager, name);
    OH_ResourceManager_ReleaseNativeResourceManager(manager);
    return makeString(env, result);
  } catch (...) {
    OH_ResourceManager_ReleaseNativeResourceManager(manager);
    throwCurrentException(env);
    return nullptr;
  }
}

napi_value setActive(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  napi_value arguments[1];
  bool active = true;
  if (!readArguments(env, info, arguments, &self))
    return nullptr;
  if (napi_get_value_bool(env, arguments[0], &active) != napi_ok) {
    napi_throw_type_error(env, nullptr, "Expected a boolean.");
    return nullptr;
  }
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  try {
    runtime->setActive(active);
  } catch (...) {
    throwCurrentException(env);
  }
  return nullptr;
}

napi_value handleMemoryPressure(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  if (napi_get_cb_info(env, info, nullptr, nullptr, &self, nullptr) != napi_ok)
    return nullptr;
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  try {
    runtime->handleMemoryPressure();
  } catch (...) {
    throwCurrentException(env);
  }
  return nullptr;
}

bool readDisplay(napi_env env, napi_value (&arguments)[3], margelo::nitro::renderer::HarmonyDisplay& display) {
  double values[3];
  for (size_t index = 0; index < 3; ++index) {
    if (napi_get_value_double(env, arguments[index], &values[index]) != napi_ok) {
      napi_throw_type_error(env, nullptr, "Expected width, height and density numbers.");
      return false;
    }
  }
  for (double value : values) {
    if (!std::isfinite(value) || value < 0) {
      napi_throw_range_error(env, nullptr, "Width, height and density must be finite and not negative.");
      return false;
    }
  }
  if (values[2] == 0) {
    napi_throw_range_error(env, nullptr, "Density must be greater than zero.");
    return false;
  }
  display = {static_cast<float>(values[0]), static_cast<float>(values[1]), static_cast<float>(values[2])};
  return true;
}

// attachWindow(content: NodeContent, width: number, height: number, density: number), sizes in vp.
napi_value attachWindow(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  napi_value arguments[4];
  if (!readArguments(env, info, arguments, &self))
    return nullptr;
  ArkUI_NodeContentHandle content = nullptr;
  if (OH_ArkUI_GetNodeContentFromNapiValue(env, arguments[0], &content) != 0 || content == nullptr) {
    napi_throw_type_error(env, nullptr, "Expected a NodeContent.");
    return nullptr;
  }
  napi_value sizes[3] = {arguments[1], arguments[2], arguments[3]};
  margelo::nitro::renderer::HarmonyDisplay display;
  if (!readDisplay(env, sizes, display))
    return nullptr;
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  try {
    runtime->attachWindow(content, display);
  } catch (...) {
    throwCurrentException(env);
  }
  return nullptr;
}

// resize(width: number, height: number, density: number), sizes in vp.
napi_value resize(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  napi_value arguments[3];
  margelo::nitro::renderer::HarmonyDisplay display;
  if (!readArguments(env, info, arguments, &self) || !readDisplay(env, arguments, display))
    return nullptr;
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  try {
    runtime->resize(display);
  } catch (...) {
    throwCurrentException(env);
  }
  return nullptr;
}

// detachWindow(): removes the window from its ContentSlot. Call before the NodeContent is released.
napi_value detachWindow(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  if (napi_get_cb_info(env, info, nullptr, nullptr, &self, nullptr) != napi_ok)
    return nullptr;
  auto* runtime = unwrap(env, self);
  if (runtime == nullptr)
    return nullptr;
  try {
    runtime->detachWindow();
  } catch (...) {
    throwCurrentException(env);
  }
  return nullptr;
}

// Tears the VM down now instead of when ArkTS collects the wrapper. Not callable from inside JS this runtime runs.
napi_value destroy(napi_env env, napi_callback_info info) {
  napi_value self = nullptr;
  if (napi_get_cb_info(env, info, nullptr, nullptr, &self, nullptr) != napi_ok)
    return nullptr;
  void* runtime = nullptr;
  if (napi_remove_wrap(env, self, &runtime) == napi_ok)
    delete static_cast<HarmonyRuntime*>(runtime);
  return nullptr;
}

napi_value initialize(napi_env env, napi_value exports) {
  // Registration is idempotent, so a second module load is harmless.
  margelo::nitro::core::registerAllHybridClasses();
  margelo::nitro::renderer::registerAllHybridClasses();
  const napi_property_descriptor methods[] = {
      {"evaluateFile", nullptr, evaluateFile, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"evaluateRawFile", nullptr, evaluateRawFile, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"setActive", nullptr, setActive, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"handleMemoryPressure", nullptr, handleMemoryPressure, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"attachWindow", nullptr, attachWindow, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"detachWindow", nullptr, detachWindow, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"resize", nullptr, resize, nullptr, nullptr, nullptr, napi_default, nullptr},
      {"destroy", nullptr, destroy, nullptr, nullptr, nullptr, napi_default, nullptr},
  };
  napi_value runtimeClass = nullptr;
  if (napi_define_class(env, "JSRuntime", NAPI_AUTO_LENGTH, construct, nullptr, std::size(methods), methods,
                        &runtimeClass) != napi_ok ||
      napi_set_named_property(env, exports, "JSRuntime", runtimeClass) != napi_ok) {
    napi_throw_error(env, nullptr, "Could not define JSRuntime.");
    return nullptr;
  }
  return exports;
}

napi_module nitroUIModule = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = initialize,
    .nm_modname = "NitroUIRuntime",
    .nm_priv = nullptr,
    .reserved = {nullptr},
};
} // namespace

extern "C" __attribute__((constructor)) void registerNitroUIRuntimeModule() {
  napi_module_register(&nitroUIModule);
}
