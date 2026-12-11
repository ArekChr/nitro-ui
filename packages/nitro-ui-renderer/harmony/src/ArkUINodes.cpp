#include <NitroUIRenderer/ArkUINodes.hpp>
#include <arkui/native_interface.h>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace margelo::nitro::renderer::arkui {

ArkUI_NativeNodeAPI_1& api() {
  static auto* nodeAPI =
      static_cast<ArkUI_NativeNodeAPI_1*>(OH_ArkUI_QueryModuleInterfaceByName(ARKUI_NATIVE_NODE, "ArkUI_NativeNodeAPI_1"));
  if (nodeAPI == nullptr)
    throw std::runtime_error("The ArkUI node API is not available.");
  return *nodeAPI;
}

void setFloats(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, std::initializer_list<float> values) {
  std::vector<ArkUI_NumberValue> numbers;
  numbers.reserve(values.size());
  for (float value : values)
    numbers.push_back({.f32 = value});
  ArkUI_AttributeItem item{.value = numbers.data(), .size = static_cast<int32_t>(numbers.size())};
  api().setAttribute(node, attribute, &item);
}

void setInt(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, int32_t value) {
  ArkUI_NumberValue number{.i32 = value};
  ArkUI_AttributeItem item{.value = &number, .size = 1};
  api().setAttribute(node, attribute, &item);
}

void setColor(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, uint32_t argb) {
  ArkUI_NumberValue number{.u32 = argb};
  ArkUI_AttributeItem item{.value = &number, .size = 1};
  api().setAttribute(node, attribute, &item);
}

void setObject(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, void* object) {
  ArkUI_AttributeItem item{.object = object};
  api().setAttribute(node, attribute, &item);
}

uint32_t argbFromRGBA(double rgba) {
  if (!std::isfinite(rgba) || rgba < 0 || rgba > 0xffffffff || std::floor(rgba) != rgba)
    throw std::invalid_argument("A color must be an integer between 0 and 0xffffffff.");
  const auto value = static_cast<uint32_t>(rgba);
  return (value >> 8) | (value << 24);
}

double rgbaFromARGB(uint32_t argb) {
  return static_cast<double>((argb << 8) | (argb >> 24));
}

} // namespace margelo::nitro::renderer::arkui
