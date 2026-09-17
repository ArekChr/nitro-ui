// swift-tools-version: 6.4

import PackageDescription

let package = Package(
    name: "ReactNitroRenderer",
    platforms: [.iOS(.v15), .macOS(.v12)],
    products: [
        .library(name: "ReactNitroRenderer", targets: ["ReactNitroRenderer"]),
    ],
    dependencies: [
        .package(path: "../nitro-modules"),
    ],
    targets: [
        .target(
            name: "ReactNitroRenderer",
            dependencies: [
                .product(name: "NitroModules", package: "nitro-modules"),
            ],
            swiftSettings: [
                .interoperabilityMode(.Cxx),
            ]
        ),
    ],
    cxxLanguageStandard: .cxx20
)
