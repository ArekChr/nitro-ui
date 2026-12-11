#pragma once

#include <arkui/native_node.h>
#include <initializer_list>

namespace margelo::nitro::renderer::arkui {
// The ArkUI node API, queried once on first use. Every node call must run on the ArkTS main thread.
ArkUI_NativeNodeAPI_1& api();

void setFloats(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, std::initializer_list<float> values);
void setInt(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, int32_t value);
void setColor(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, uint32_t argb);
void setObject(ArkUI_NodeHandle node, ArkUI_NodeAttributeType attribute, void* object);

// Converts the JS `0xRRGGBBAA` color to ArkUI's `0xAARRGGBB`; throws unless it is an integer in range.
uint32_t argbFromRGBA(double rgba);
double rgbaFromARGB(uint32_t argb);
} // namespace margelo::nitro::renderer::arkui
