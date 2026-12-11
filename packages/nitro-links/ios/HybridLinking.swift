internal import Foundation
internal import NitroModules
internal import NitroUIRuntime
internal import UIKit

final class HybridLinking: HybridLinkingSpec {
  private var listeners: [UUID: any Callback<String, Void>] = [:]
  private var observer: (any NSObjectProtocol)?

  override init() throws {
    try super.init()
    MainActor.assumeIsolated { _ = LinkingHost.shared }
    observer = NotificationCenter.default.addObserver(
      forName: LinkingHost.urlReceived, object: nil, queue: nil
    ) { [weak self] notification in
      guard let url = notification.object as? String, let self else { return }
      for listener in Array(self.listeners.values) { listener.callAndForget(url) }
    }
  }

  deinit {
    if let observer { NotificationCenter.default.removeObserver(observer) }
  }

  func addOnURLReceivedListener(listener: any Callback<String, Void>) throws -> ListenerSubscription {
    let id = UUID()
    listeners[id] = listener
    let remove: any Callback<(), Void> = .native { [weak self] in
      self?.listeners.removeValue(forKey: id)
    }
    return ListenerSubscription(remove: remove)
  }

  static func getInitialURL() throws -> any Promise<String?> {
    MainActor.assumeIsolated { LinkingHost.shared.getInitialURL() }
  }

  static func canOpenURL(url: String) throws -> any Promise<Bool> {
    try MainActor.assumeIsolated {
      let target = try targetURL(url)
      return .resolved(with: UIApplication.shared.canOpenURL(target))
    }
  }

  static func openSettings() throws -> any Promise<Void> {
    try openURL(url: UIApplication.openSettingsURLString)
  }

  static func openURL(url: String) throws -> any Promise<Void> {
    let target = try targetURL(url)
    let promise: any Promise<Void> = .pending()
    UIApplication.shared.open(target) { opened in
      if opened {
        promise.resolve()
      } else {
        promise.reject(error: RuntimeError("No app could open \(url)."))
      }
    }
    return promise
  }

  private static func targetURL(_ url: String) throws -> URL {
    guard !url.isEmpty, let target = URL(string: url) else {
      throw RuntimeError("\(url) is not a valid URL.")
    }
    return target
  }
}

/// Turns the URLs that the app's scenes are opened with into the initial URL and URL events.
@MainActor
final class LinkingHost: SceneURLObserver {
  static let shared = LinkingHost()
  nonisolated static let urlReceived = Notification.Name("NitroLinksURLReceived")

  private var waiting: [any Promise<String?>] = []

  private init() {
    NitroUISceneDelegate.addURLObserver(self)
  }

  /// Resolves with the first scene's URL once that scene has connected.
  func getInitialURL() -> any Promise<String?> {
    if let options = NitroUISceneDelegate.firstConnectionOptions {
      return .resolved(with: Self.url(of: options)?.absoluteString)
    }
    let promise: any Promise<String?> = .pending()
    waiting.append(promise)
    return promise
  }

  func scene(_ scene: UIScene, willConnectTo session: UISceneSession, options connectionOptions: UIScene.ConnectionOptions) {
    let url = Self.url(of: connectionOptions)
    guard connectionOptions === NitroUISceneDelegate.firstConnectionOptions else {
      // Scenes after the first deliver their URL as an event.
      if let url { deliver(url) }
      return
    }
    for promise in waiting { promise.resolve(result: url?.absoluteString) }
    waiting.removeAll()
  }

  func scene(_ scene: UIScene, openURLContexts URLContexts: Set<UIOpenURLContext>) {
    if let url = URLContexts.first?.url { deliver(url) }
  }

  func scene(_ scene: UIScene, continue userActivity: NSUserActivity) {
    if let url = Self.webURL(userActivity) { deliver(url) }
  }

  /// Delivers a URL to current listeners. Unobserved URLs are discarded.
  private func deliver(_ url: URL) {
    NotificationCenter.default.post(name: Self.urlReceived, object: url.absoluteString)
  }

  private static func url(of options: UIScene.ConnectionOptions) -> URL? {
    options.urlContexts.first?.url ?? options.userActivities.compactMap { webURL($0) }.first
  }

  /// Only web activities, such as universal links, carry a URL.
  private static func webURL(_ activity: NSUserActivity) -> URL? {
    activity.activityType == NSUserActivityTypeBrowsingWeb ? activity.webpageURL : nil
  }
}
