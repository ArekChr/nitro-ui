// swift-tools-version: 6.4

import PackageDescription

let package = Package(
    name: "NitroModules",
    products: [
        .library(
            name: "NitroModules",
            targets: ["NitroModulesCxx", "NitroModulesSwift", "NitroModulesSwiftBridge"]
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
            name: "NitroModulesSwift",
            dependencies: ["NitroModulesCxx"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
        .target(
            name: "NitroModulesSwiftBridge",
            dependencies: ["NitroModulesSwift"],
            cxxSettings: [
                // Import SwiftPM's generated Swift module map from C++.
                .unsafeFlags(["-fmodules", "-fcxx-modules", "-Wall", "-Wextra", "-Wpedantic"]),
            ]
        ),
        .testTarget(
            name: "NitroModulesInteropTests",
            dependencies: ["NitroModulesSwiftBridge"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
