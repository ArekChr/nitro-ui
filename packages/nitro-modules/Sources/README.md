# SwiftPM interop scaffold

The targets depend on each other in this direction:

```text
NitroModulesSwiftBridge (C++ callers)
  └─ NitroModulesSwift (Swift implementations)
       └─ NitroModulesCxx (C++ base types)
```

`NitroModulesCxx` contains the C++ declarations that Swift can import. Its public
headers live in `include/NitroModulesCxx/`, with `NitroModulesCxx.h` as the umbrella
header. It must not depend on either of the other targets.

`NitroModulesSwift` imports those base types and implements the Swift APIs.
`NitroModulesSwiftBridge` contains C++ code that calls those Swift APIs. Despite
its name, the bridge is a C++ target, not a Swift target.

With the Swift 6.4 toolchain, SwiftPM supplies a module map for the generated
`NitroModulesSwift-Swift.h`. The bridge enables Clang C++ modules and imports that
module using `#pragma clang module import NitroModulesSwift`, so it does not need
to locate the generated header in a particular build directory. Keep this import
in the bridge's implementation files, not its public headers.

The example calls `besen.test()` in C++, which calls `swiftOnlyFunc()` in Swift.
Swift constructs a C++ `RoundTripResult` and returns its integer value, `42`.
The example app and the SwiftPM test both enter through `besen.test()`.

This module-import setup does not yet support exposing our C++ base types in
Swift's public function signatures: the generated header does not include their
declarations. [Swift's interop guide](https://www.swift.org/documentation/cxx-interop/)
requires those declarations before the generated header, which needs additional
integration when that header is compiled as a separate Clang module.

Run the example's test from this package directory with `swift test`.
The existing runtime in `cpp/` and `ios/` is not part of this scaffold yet.
