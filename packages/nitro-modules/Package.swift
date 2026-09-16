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
            name: "NitroModulesCxx"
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
            dependencies: ["NitroModulesCxx", "NitroModulesSwift"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
