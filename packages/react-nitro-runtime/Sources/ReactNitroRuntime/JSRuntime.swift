import CxxStdlib
import Foundation
import NitroModulesAppleSwift
import ReactNitroRuntimeCxx

/// A Hermes runtime with Nitro and the core and renderer HybridObjects installed.
/// JavaScript runs on the main thread so it can call UIKit synchronously.
@MainActor
public final class JSRuntime {
  private var runtime: margelo.nitro.JSRuntime
  private let bundle: Bundle

  /// Creates a runtime that resolves JavaScript files relative to the given bundle.
  public init(bundle: Bundle = .main) {
    self.bundle = bundle
    self.runtime = margelo.nitro.JSRuntime()
  }

  /// Prepares a bundle resource for later execution, throwing on loading or parsing errors.
  public func prepareJavaScript(fromFile path: String) throws -> PreparedJavaScript {
    let resolvedPath = resolveFilePath(path)
    let result = self.runtime.prepareJavaScriptFromFile(std.string(resolvedPath))
    if result.hasError() {
      throw RuntimeError.from(cppError: result.error())
    }
    return PreparedJavaScript(value: margelo.nitro.getPreparedJavaScript(result))
  }

  /// Executes prepared JavaScript and returns its stringified result.
  public func runPreparedJavaScript(preparedJavaScript: PreparedJavaScript) throws -> String {
    let result = self.runtime.runPreparedJavaScript(preparedJavaScript.value)
    return try unwrap(result)
  }

  /// Executes a bundle resource and returns its stringified result.
  public func runJavaScript(fromFile path: String) throws -> String {
    let resolvedPath = resolveFilePath(path)
    let result = self.runtime.runJavaScriptFromFile(std.string(resolvedPath))
    return try unwrap(result)
  }

  private func resolveFilePath(_ path: String) -> String {
    return bundle.bundleURL.appendingPathComponent(path).path
  }

  private func unwrap(_ result: margelo.nitro.RuntimeResult) throws -> String {
    if result.hasError() {
      throw RuntimeError(String(result.getErrorStringified()))
    }
    return String(result.getResultStringified())
  }
}
