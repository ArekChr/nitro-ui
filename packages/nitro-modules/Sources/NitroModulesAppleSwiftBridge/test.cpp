#include <NitroModulesSwiftBridge/test.hpp>

// SwiftPM supplies this module map and its generated NitroModulesSwift-Swift.h.
#pragma clang module import NitroModulesSwift

namespace besen {

int32_t test() {
  return NitroModulesSwift::swiftOnlyFunc();
}

} // namespace besen
