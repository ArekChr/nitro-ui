//
//  ViewController.swift
//  React Nitro Example
//
//  Created by Marc Rousavy on 16.09.26.
//

import UIKit
import NitroModulesAppleSwift

class ViewController: UIViewController {

  override func viewDidLoad() {
    super.viewDidLoad()
    let result = HermesExampleEvaluate()
    print(result)
    
    let arrayBuffer = NitroModulesAppleSwift.ArrayBuffer.allocate(size: 1024)
    print(arrayBuffer)

    let label = UILabel()
    label.text = result
    label.font = .preferredFont(forTextStyle: .title2)
    label.textAlignment = .center
    label.numberOfLines = 0
    label.translatesAutoresizingMaskIntoConstraints = false
    view.addSubview(label)
    NSLayoutConstraint.activate([
      label.centerXAnchor.constraint(equalTo: view.centerXAnchor),
      label.centerYAnchor.constraint(equalTo: view.centerYAnchor),
      label.leadingAnchor.constraint(greaterThanOrEqualTo: view.layoutMarginsGuide.leadingAnchor),
      label.trailingAnchor.constraint(lessThanOrEqualTo: view.layoutMarginsGuide.trailingAnchor),
    ])
  }


}
