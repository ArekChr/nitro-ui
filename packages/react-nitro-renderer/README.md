# React Nitro Renderer

Install JavaScript dependencies from the repository root with `bun install`.

The Swift package exposes the `ReactNitroRenderer` library and depends on the
local `../nitro-modules` package. Add Swift sources under
`Sources/ReactNitroRenderer/` and use `import NitroModulesAppleSwift` to access
Nitro's Swift types. C++ interoperability is enabled for Nitro's C++-backed types.

Generated sources are compiled in dependency order:

- `ReactNitroRendererCxx`: `nitrogen/generated/shared/c++`.
- `ReactNitroRendererAppleCxx`: the generated C++ bridge declarations imported by Swift.
- `ReactNitroRenderer`: handwritten Swift plus `nitrogen/generated/ios/swift`.
- `ReactNitroRendererSwiftBridge`: `nitrogen/generated/ios/c++` and the generated bridge implementation that calls Swift.

The `ReactNitroRenderer` product includes both the Swift module and its C++ wrappers.
Generated Swift imports `ReactNitroRendererAppleCxx` explicitly. Keep changes to
generated code in Nitrogen's templates and regenerate with `bun run specs`.

Build the Swift package from this directory:

```bash
swift build
```

Use Swift 6.4's default Swift Build backend (or Xcode). The C++ wrappers use its
`GENERATED_MODULEMAP_DIR` to include Swift's generated header after the C++ types
it references; importing that header as an isolated Clang module loses those types.

Generate native bindings from the TypeScript specs with `bun run specs`.
