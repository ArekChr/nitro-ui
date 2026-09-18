import NitroModulesAppleSwift
import UIKit

class HybridViewController: HybridViewControllerSpec, ViewController {
  let viewController: UIViewController
  
  var view: any HybridViewSpec {
    return HybridView(viewController.view)
  }
  
  init(viewController: UIViewController) {
    self.viewController = viewController
  }
}
