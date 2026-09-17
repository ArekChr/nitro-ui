import Foundation
import NitroModulesAppleSwift

final class HybridClock: HybridClockSpec {
  private let queue = DispatchQueue(label: "com.margelo.nitro.clock")
  private let lock = NSLock()
  private var timers: [Double: DispatchSourceTimer] = [:]
  private var nextId: Double = 1

  func setTimeout(ms: Double, callback: @escaping () -> Void) throws -> Double {
    // Match JavaScript timers: invalid or overflowing delays become immediate.
    let delay = ms.isFinite && ms > 0 && ms <= Double(Int32.max) ? ms / 1_000 : 0
    let timer = DispatchSource.makeTimerSource(queue: queue)

    lock.lock()
    defer { lock.unlock() }

    let id = nextId
    nextId += 1
    timer.setEventHandler { [weak self] in
      guard let timer = self?.removeTimer(id: id) else { return }
      timer.cancel()
      // Nitro dispatches this callback back to its JavaScript runtime.
      callback()
    }
    timer.schedule(deadline: .now() + delay)
    timers[id] = timer
    timer.activate()
    return id
  }

  func clearTimeout(id: Double) throws {
    removeTimer(id: id)?.cancel()
  }

  private func removeTimer(id: Double) -> DispatchSourceTimer? {
    lock.lock()
    defer { lock.unlock() }
    return timers.removeValue(forKey: id)
  }

  func dispose() {
    lock.lock()
    let pendingTimers = timers
    timers.removeAll()
    lock.unlock()

    for timer in pendingTimers.values {
      timer.cancel()
    }
  }

  deinit {
    dispose()
  }
}
