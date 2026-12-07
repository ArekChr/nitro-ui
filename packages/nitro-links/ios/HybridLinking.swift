internal import Foundation
internal import NitroModules
internal import UIKit

final class HybridLinking: HybridLinkingSpec {
  private var listeners: [UUID: any Callback<String, Void>] = [:]
  private var observer: (any NSObjectProtocol)?

  override init() throws {
    try super.init()
    MainActor.assumeIsolated { LinkingHost.install() }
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
    return ListenerSubscription(
      remove: .native { [weak self] in
        self?.listeners.removeValue(forKey: id)
      })
  }

  static func getInitialURL() throws -> any Promise<String?> {
    MainActor.assumeIsolated {
      LinkingHost.install()
      return .resolved(with: LinkingHost.initialURL)
    }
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

/// Turns the application and scene events that the NitroUI runtime posts into the initial URL and URL events.
///
/// The names match `NitroUIHostEvents` in nitro-ui-runtime, which this package doesn't depend on.
@MainActor
enum LinkingHost {
  nonisolated static let urlReceived = Notification.Name("NitroLinksURLReceived")
  private static let launchedEvent = Notification.Name("NitroUIDidFinishLaunching")
  private static let sceneEvent = Notification.Name("NitroUISceneWillConnect")
  private static let openURLEvent = Notification.Name("NitroUIOpenURL")
  private static let userActivityEvent = Notification.Name("NitroUIContinueUserActivity")
  private static let requestLaunchEvents = Notification.Name("NitroUIRequestLaunchEvents")

  private(set) static var initialURL: String?
  private static var installed = false
  private static var initialized = false
  private static var connectedScene = false
  private static var applicationLaunchURL: URL?
  private static var observers: [any NSObjectProtocol] = []

  /// Observes the runtime's events, then receives the launch events it posted before JavaScript loaded this module.
  static func install() {
    guard !installed else { return }
    installed = true
    observe(openURLEvent) { if let url = $0.object as? URL { openFromHost(url) } }
    observe(userActivityEvent) { if let activity = $0.object as? NSUserActivity { open(activity) } }
    observe(UIApplication.didBecomeActiveNotification) { _ in applicationLaunchURL = nil }
    observe(launchedEvent, handleLaunch)
    observe(sceneEvent, handleLaunch)
    let replay: (Notification) -> Void = { event in
      MainActor.assumeIsolated { handleLaunch(event) }
    }
    NotificationCenter.default.post(name: requestLaunchEvents, object: replay)
  }

  private static func handleLaunch(_ event: Notification) {
    switch event.name {
    case launchedEvent:
      didFinishLaunching(options: event.object as? [UIApplication.LaunchOptionsKey: Any])
    case sceneEvent:
      if let options = event.object as? UIScene.ConnectionOptions { connect(options: options) }
    default:
      break
    }
  }

  private static func observe(_ name: Notification.Name, _ handler: @escaping @MainActor (Notification) -> Void) {
    observers.append(
      NotificationCenter.default.addObserver(forName: name, object: nil, queue: nil) { notification in
        MainActor.assumeIsolated { handler(notification) }
      })
  }

  /// Captures a non-scene launch. Scene connection options can supply a later initial URL.
  private static func didFinishLaunching(options: [UIApplication.LaunchOptionsKey: Any]?) {
    let activity = options?[.userActivityDictionary] as? [String: Any]
    let userActivity = activity?["UIApplicationLaunchOptionsUserActivityKey"] as? NSUserActivity
    let url = options?[.url] as? URL ?? webURL(userActivity)
    // A replay after the app became active has had its legacy launch callback already.
    if !usesScenes, UIApplication.shared.applicationState != .active {
      applicationLaunchURL = url
    }
    if url != nil || !usesScenes {
      completeInitialURL(url)
    }
  }

  /// Captures the first scene's launch URL; later scenes deliver theirs as URL events.
  private static func connect(options: UIScene.ConnectionOptions) {
    let url =
      options.urlContexts.first?.url ?? options.userActivities.compactMap { webURL($0) }.first
    if !connectedScene {
      connectedScene = true
      completeInitialURL(url)
    } else if let url {
      open(url)
    }
  }

  /// Suppresses a legacy launch callback already exposed through getInitialURL().
  private static func openFromHost(_ url: URL) {
    let launchURL = applicationLaunchURL
    applicationLaunchURL = nil
    if url != launchURL { open(url) }
  }

  /// Delivers browsing-web activities; other activity types are ignored.
  private static func open(_ activity: NSUserActivity) {
    if let url = webURL(activity) { open(url) }
  }

  /// Delivers a URL to current listeners. Unobserved URLs are discarded.
  private static func open(_ url: URL) {
    NotificationCenter.default.post(name: urlReceived, object: url.absoluteString)
  }

  private static var usesScenes: Bool {
    Bundle.main.object(forInfoDictionaryKey: "UIApplicationSceneManifest") != nil
  }

  private static func completeInitialURL(_ url: URL?) {
    guard !initialized else { return }
    initialized = true
    initialURL = url?.absoluteString
  }

  private static func webURL(_ activity: NSUserActivity?) -> URL? {
    guard activity?.activityType == NSUserActivityTypeBrowsingWeb else { return nil }
    return activity?.webpageURL
  }
}
