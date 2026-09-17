// swift-tools-version: 6.4

import PackageDescription

let package = Package(
    name: "NitroModules",
    products: [
        .library(
            name: "NitroModules",
            targets: [
                "NitroModulesCxx",
                "NitroModulesAppleCxx",
                "NitroModulesAppleSwift",
                "NitroModulesAppleSwiftBridge"
            ]
        ),
    ],
    targets: [
        .target(
            name: "NitroModulesCxx",
            cxxSettings: [
                .unsafeFlags(["-Wall", "-Wextra", "-Wpedantic"]),
            ]
        ),
        .target(
            name: "NitroModulesAppleCxx",
            dependencies: ["NitroModulesCxx"],
            cxxSettings: [
                .unsafeFlags(["-Wall", "-Wextra", "-Wpedantic"]),
            ]
        ),
        .target(
            name: "NitroModulesAppleSwift",
            dependencies: ["NitroModulesCxx", "NitroModulesAppleCxx"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
        .target(
            name: "NitroModulesAppleSwiftBridge",
            dependencies: ["NitroModulesAppleSwift"],
            cxxSettings: [
                // Import SwiftPM's generated Swift module map from C++.
                .unsafeFlags(["-fmodules", "-fcxx-modules", "-Wall", "-Wextra", "-Wpedantic"]),
            ]
        ),
        .testTarget(
            name: "NitroModulesInteropTests",
            dependencies: ["NitroModulesAppleSwiftBridge"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
