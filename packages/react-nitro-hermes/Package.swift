// swift-tools-version: 6.4

import Foundation
import PackageDescription

// This checked-in description is derived from Hermes' own CMake targets.
// Regenerate with `python3 scripts/generate.py` when updating the submodule.
struct BuildSettings: Decodable {
    let targets: [Component]

    struct Component: Decodable {
        let name: String
        let sources: [String]
        let defines: [String]
        let includes: [String]
    }
}

let root = URL(fileURLWithPath: #filePath).deletingLastPathComponent()
let settings = try JSONDecoder().decode(
    BuildSettings.self,
    from: Data(contentsOf: root.appendingPathComponent("Generated/BuildSettings.json"))
)

let targets: [Target] = settings.targets.map { component in
    let definitions = component.defines.map { $0.split(separator: "=", maxSplits: 1).map(String.init) }
    // Swift Build partially links each target. Hidden symbols become local at
    // that step, so symbols shared by Hermes' components must stay visible.
    // The warning exclusions match upstream and omit Xcode's extra truncation warnings.
    let cSettings: [CSetting] = definitions.map { .define($0[0], to: $0.count == 2 ? $0[1] : nil) }
        + component.includes.map { .headerSearchPath($0) }
        + [.define("NDEBUG", .when(configuration: .release))]
        + [.unsafeFlags(["-fno-strict-aliasing", "-fno-strict-overflow", "-fvisibility=default",
                         "-Wno-shorten-64-to-32", "-Wno-invalid-offsetof"])]
    var cxxSettings: [CXXSetting] = definitions.map { .define($0[0], to: $0.count == 2 ? $0[1] : nil) }
        + component.includes.map { .headerSearchPath($0) }
        + [.define("NDEBUG", .when(configuration: .release))]
        + [.unsafeFlags(["-fno-strict-aliasing", "-fno-strict-overflow", "-fvisibility=default",
                         "-fno-visibility-inlines-hidden",
                         "-Wno-shorten-64-to-32", "-Wno-invalid-offsetof"])]

    // Match upstream's exception and RTTI boundaries, including public vtables.
    switch component.name {
    case "Hermes", "HermesJSI":
        cxxSettings.append(.unsafeFlags(["-fexceptions", "-frtti"]))
    case "HermesRuntimeTypeInfo":
        cxxSettings.append(.unsafeFlags(["-fno-exceptions", "-frtti"]))
    default:
        cxxSettings.append(.unsafeFlags(["-fno-exceptions", "-fno-rtti"]))
    }

    return .target(
        name: component.name,
        dependencies: component.name == "Hermes"
            ? settings.targets.filter { $0.name != "Hermes" }.map { .target(name: $0.name) }
            : [],
        path: ".",
        sources: component.sources,
        publicHeadersPath: "Modules/\(component.name)",
        cSettings: cSettings,
        cxxSettings: cxxSettings,
        linkerSettings: [.linkedFramework("Foundation"), .linkedFramework("CoreFoundation")]
    )
}

let package = Package(
    name: "ReactNitroHermes",
    platforms: [.iOS(.v15), .macOS(.v12)],
    products: [.library(name: "Hermes", targets: ["Hermes"])],
    targets: targets + [
        .executableTarget(
            name: "HermesSmokeTest",
            dependencies: ["Hermes"],
            path: "Tests/HermesSmokeTest",
            cxxSettings: [.unsafeFlags(["-Wall", "-Wextra", "-Wpedantic"])]
        ),
    ],
    // Hermes' bundled LLVM headers require C++17 with current libc++.
    cxxLanguageStandard: .cxx17
)
