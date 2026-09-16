// swift-tools-version: 6.4

import PackageDescription

let package = Package(
    name: "NitroCore",
    products: [
        .library(
            name: "NitroCore",
            targets: ["NitroCoreCxx", "NitroCoreSwift", "NitroCoreSwiftBridge"]
        ),
    ],
    targets: [
        .target(
            name: "NitroCoreCxx"
        ),
        .target(
            name: "NitroCoreSwift",
            dependencies: ["NitroCoreCxx"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
        .target(
            name: "NitroCoreSwiftBridge",
            dependencies: ["NitroCoreCxx", "NitroCoreSwift"],
            swiftSettings: [
                .enableUpcomingFeature("ApproachableConcurrency"),
                .interoperabilityMode(.Cxx),
            ]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
