import NitroModulesAppleSwift
import UIKit

class HybridWindow: HybridWindowSpec {
  private let window: UIWindow
  var screen: any HybridScreenSpec {
    return HybridScreen(screen: window.screen)
  }
  
  init(window: UIWindow) {
    self.window = window
  }
  
  func makeKeyAndVisible() throws {
    window.makeKeyAndVisible()
  }
}
