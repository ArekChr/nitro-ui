cmake_minimum_required(VERSION 3.22.1)
project(NitroUIHarmony LANGUAGES C CXX ASM)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
include("${NITRO_UI_CONFIG_DIRECTORY}/config.cmake")
set(NITRO "${NITRO_CORE}/native")
# The OHOS toolchain passes --gcc-toolchain to every compile; Yoga builds with -Werror.
add_compile_options(-Wno-unused-command-line-argument)

set(HERMES_ENABLE_NAPI OFF CACHE BOOL "" FORCE)
set(HERMES_ENABLE_TOOLS OFF CACHE BOOL "" FORCE)
set(HERMES_ENABLE_TEST_SUITE OFF CACHE BOOL "" FORCE)
# Android gets Intl through Java; HarmonyOS has no such backend yet.
set(HERMES_ENABLE_INTL OFF CACHE BOOL "" FORCE)
set(HERMES_ENABLE_DEBUGGER OFF CACHE BOOL "" FORCE)
set(HERMES_ALLOW_BOOST_CONTEXT 0 CACHE STRING "" FORCE)
set(HERMESVM_ALLOW_JIT 0 CACHE STRING "" FORCE)
set(HERMESVM_INTERNAL_JAVASCRIPT_NATIVE ON CACHE BOOL "" FORCE)
set(HERMES_BUILD_SHARED_JSI ON CACHE BOOL "" FORCE)
set(HERMES_IS_ANDROID OFF CACHE BOOL "" FORCE)
set(HERMES_IS_MOBILE_BUILD ON CACHE BOOL "" FORCE)
set(HERMES_SLOW_DEBUG OFF CACHE BOOL "" FORCE)
set(IMPORT_HOST_COMPILERS "${NITRO_UI_RUNTIME}/android/cmake/ImportHostCompilers.cmake" CACHE FILEPATH "" FORCE)
# Keep the Hermes optimization flags local to the engine in Debug builds.
set(NITRO_UI_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
set(NITRO_UI_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
string(APPEND CMAKE_C_FLAGS_DEBUG " -O3 -DNDEBUG")
string(APPEND CMAKE_CXX_FLAGS_DEBUG " -O3 -DNDEBUG")
add_subdirectory("${NITRO_HERMES}/hermes" hermes EXCLUDE_FROM_ALL)
set(CMAKE_C_FLAGS_DEBUG "${NITRO_UI_C_FLAGS_DEBUG}")
set(CMAKE_CXX_FLAGS_DEBUG "${NITRO_UI_CXX_FLAGS_DEBUG}")

add_subdirectory("${NITRO_UI_LAYOUT}" layout EXCLUDE_FROM_ALL)
# Static Hermes uses NDEBUG to select the VM object layout.
target_compile_definitions(NitroUILayout PRIVATE $<$<CONFIG:Debug>:NDEBUG>)
add_subdirectory("${NITRO_UI_LAYOUT_PROVIDER}" layout-provider EXCLUDE_FROM_ALL)

file(GLOB NITRO_SHARED CONFIGURE_DEPENDS "${NITRO}/cpp/src/*.cpp")
file(GLOB NITRO_HARMONY CONFIGURE_DEPENDS "${NITRO}/harmony/src/*.cpp")
add_library(NitroModules STATIC ${NITRO_SHARED} ${NITRO_HARMONY})
add_library(nitro-core::NitroModules ALIAS NitroModules)
target_compile_definitions(NitroModules PUBLIC NITRO_JSI_HAS_FAST_UTF16=true)
target_compile_definitions(NitroModules PUBLIC NITRO_UI_CORE_VERSION="${NITRO_UI_CORE_VERSION}")
target_include_directories(NitroModules PUBLIC "${NITRO}/cpp/include" "${NITRO}/harmony/include")
target_link_libraries(NitroModules PUBLIC jsi ace_napi.z hilog_ndk.z)

foreach(MODULE IN ITEMS Core Renderer)
  string(TOUPPER "${MODULE}" PACKAGE_NAME)
  set(PACKAGE "${NITRO_UI_${PACKAGE_NAME}}")
  set(GENERATED "${PACKAGE}/nitrogen/generated")
  add_library(NitroUI${MODULE} STATIC)
  include("${GENERATED}/harmony/NitroUI${MODULE}+autolinking.cmake")
  file(GLOB MODULE_SOURCES CONFIGURE_DEPENDS "${PACKAGE}/cpp/*.cpp" "${PACKAGE}/harmony/src/*.cpp")
  target_sources(NitroUI${MODULE} PRIVATE ${MODULE_SOURCES})
  target_include_directories(NitroUI${MODULE} PUBLIC "${GENERATED}/shared/c++/include" "${GENERATED}/harmony/c++/include"
    "${GENERATED}/harmony/include" "${PACKAGE}/cpp/include" "${PACKAGE}/harmony/include")
endforeach()
target_link_libraries(NitroUIRenderer NitroUICore NitroLayout ace_ndk.z native_drawing)
target_link_libraries(NitroUICore uv native_vsync hilog_ndk.z)

# URL and URLSearchParams need ada, which uses C++20 that OHOS clang 15 does not support yet.

add_library(NitroUIRuntime SHARED
  src/OnLoad.cpp
  src/HarmonyRuntime.cpp
  src/RawFileBuffer.cpp
  "${NITRO_UI_RUNTIME}/cpp/MainThreadDispatcher.cpp"
  "${NITRO_UI_RUNTIME}/Sources/NitroUIRuntimeCxx/MappedFileBuffer.cpp"
)
target_include_directories(NitroUIRuntime PRIVATE "${NITRO_UI_RUNTIME}/cpp" "${NITRO_UI_RUNTIME}/Sources/NitroUIRuntimeCxx")
target_link_libraries(NitroUIRuntime PRIVATE NitroUILayout NitroLayoutProvider NitroUICore NitroUIRenderer NitroModules ace_napi.z ace_ndk.z rawfile.z uv)
target_link_options(NitroUIRuntime PRIVATE -Wl,--no-undefined)
