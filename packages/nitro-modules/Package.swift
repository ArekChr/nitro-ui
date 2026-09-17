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
    dependencies: [
        .package(path: "../react-nitro-hermes"),
    ],
    targets: [
        .target(
            name: "NitroModulesCxx",
            dependencies: [
                .product(name: "HermesJSI", package: "react-nitro-hermes"),
            ],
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
                // Temporarily relax concurrency checking while migrating Promise to Swift 6.
                .swiftLanguageMode(.v5),
                .unsafeFlags(["-strict-concurrency=minimal"]),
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
    ],
    cxxLanguageStandard: .cxx20
)
