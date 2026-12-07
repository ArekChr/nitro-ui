public import Foundation
public import UIKit

/// Application and scene events that the runtime posts for optional modules, such as nitro-links.
///
/// Modules observe these names as strings, so they don't depend on the runtime. A module that starts
/// observing after launch posts `requestLaunchEvents` with a `(Notification) -> Void` as its object,
/// and the runtime calls it with the launch and first scene connection events it has already posted.
public enum NitroUIHostEvents {
  /// Object: the launch options, `[UIApplication.LaunchOptionsKey: Any]`, or nil.
  public static let didFinishLaunching = Notification.Name("NitroUIDidFinishLaunching")
  /// Object: the scene's `UIScene.ConnectionOptions`.
  public static let sceneWillConnect = Notification.Name("NitroUISceneWillConnect")
  /// Object: a `URL` opened in the running app.
  public static let openURL = Notification.Name("NitroUIOpenURL")
  /// Object: an `NSUserActivity` continued in the running app.
  public static let continueUserActivity = Notification.Name("NitroUIContinueUserActivity")
  /// Object: a `(Notification) -> Void` that receives the launch events posted so far.
  public static let requestLaunchEvents = Notification.Name("NitroUIRequestLaunchEvents")

  @MainActor fileprivate static var launchEvents: [Notification] = []
  @MainActor private static var connectedScene = false
  @MainActor private static let replay = LaunchEventReplay()

  @MainActor static func didFinishLaunching(options: [UIApplication.LaunchOptionsKey: Any]?) {
    NotificationCenter.default.addObserver(
      replay, selector: #selector(LaunchEventReplay.replay(_:)), name: requestLaunchEvents, object: nil)
    post(Notification(name: didFinishLaunching, object: options), isLaunch: true)
  }

  @MainActor static func sceneWillConnect(options: UIScene.ConnectionOptions) {
    // Only the first scene's options describe the launch; later scenes are delivered live.
    post(Notification(name: sceneWillConnect, object: options), isLaunch: !connectedScene)
    connectedScene = true
  }

  @MainActor static func open(_ url: URL) {
    post(Notification(name: openURL, object: url), isLaunch: false)
  }

  @MainActor static func `continue`(_ userActivity: NSUserActivity) {
    post(Notification(name: continueUserActivity, object: userActivity), isLaunch: false)
  }

  @MainActor private static func post(_ notification: Notification, isLaunch: Bool) {
    if isLaunch { launchEvents.append(notification) }
    NotificationCenter.default.post(notification)
  }
}

/// Hands the recorded launch events to a module that asks for them on the main thread.
@MainActor
private final class LaunchEventReplay: NSObject {
  @objc func replay(_ request: Notification) {
    guard let receive = request.object as? (Notification) -> Void else { return }
    for event in NitroUIHostEvents.launchEvents { receive(event) }
  }
}
