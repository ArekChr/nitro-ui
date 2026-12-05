internal import UIKit

final class LabelView: UILabel {
  var paragraphAlignment: TextAlignment?
  var resolvedParagraphAlignment: NSTextAlignment {
    switch paragraphAlignment {
    case .center: return .center
    case .start: return effectiveUserInterfaceLayoutDirection == .rightToLeft ? .right : .left
    case .end: return effectiveUserInterfaceLayoutDirection == .rightToLeft ? .left : .right
    case .justify: return .justified
    case nil: return .natural
    }
  }

  var contentInsets: UIEdgeInsets = .zero {
    didSet {
      guard contentInsets != oldValue else { return }
      setNeedsDisplay()
    }
  }

  override func layoutSubviews() {
    super.layoutSubviews()
    let alignment = resolvedParagraphAlignment
    if textAlignment != alignment { textAlignment = alignment }
  }

  override func drawText(in rect: CGRect) {
    let contentRect = rect.inset(by: contentInsets)
    super.drawText(in: contentRect)
  }

  /// The number of lines UILabel laid the text out in, up to `numberOfLines`.
  /// It reads a private UILabel property, so only Debug builds have it. Release builds return 0.
  /// UILabel measures its full bounds, so the count does not account for `contentInsets`.
  func countLines() -> Int {
    #if DEBUG
      guard let attributedText, attributedText.length > 0 else { return 0 }
      let key = "_measuredNumberOfLines"
      guard responds(to: NSSelectorFromString(key)) else { return 0 }
      return (value(forKey: key) as? Int) ?? 0
    #else
      return 0
    #endif
  }
}
