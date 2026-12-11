internal import UIKit

final class GestureRecognizerDelegate: NSObject, UIGestureRecognizerDelegate {
  private let shouldBegin: () throws -> Bool

  init<G: HybridGestureRecognizer>(_ gesture: G, shouldBegin: @escaping (G, any HybridViewSpec) throws -> Bool) {
    self.shouldBegin = { [weak gesture] in
      guard let gesture, let view = gesture.owner else { return false }
      return try shouldBegin(gesture, view)
    }
  }

  // A touch that lands on a scroll view still moving from a fling stops it, as in UIKit's own lists, and is not a press
  // on the content under it. Recognizers see a touch before the scroll view has stopped, so turn it away at receipt:
  // UIKit then keeps the whole touch from them. Pans still get it, so a custom pan can take over the scrolling.
  func gestureRecognizer(_ gestureRecognizer: UIGestureRecognizer, shouldReceive touch: UITouch) -> Bool {
    guard gestureRecognizer is UITapGestureRecognizer || gestureRecognizer is UILongPressGestureRecognizer else { return true }
    var ancestor = gestureRecognizer.view
    while let view = ancestor {
      if let scrollView = view as? UIScrollView, scrollView.isDecelerating { return false }
      ancestor = view.superview
    }
    return true
  }

  func gestureRecognizerShouldBegin(_ gestureRecognizer: UIGestureRecognizer) -> Bool {
    do {
      return try shouldBegin()
    } catch {
      UIErrorHandler.report(error)
      return false
    }
  }
}
