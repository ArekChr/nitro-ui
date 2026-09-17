# React Nitro Renderer

Install JavaScript dependencies from the repository root with `bun install`.

The Swift package exposes the `ReactNitroRenderer` library and depends on the
local `../nitro-modules` package. Add Swift sources under
`Sources/ReactNitroRenderer/` and use `import NitroModulesAppleSwift` to access
Nitro's Swift types. C++ interoperability is enabled for Nitro's C++-backed types.

Build the Swift package from this directory:

```bash
swift build
```

Generate native bindings from the TypeScript specs with `bun run specs`.
