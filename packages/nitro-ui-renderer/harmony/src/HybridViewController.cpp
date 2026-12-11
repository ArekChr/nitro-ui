#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroUIRenderer/HybridViewController.hpp>
#include <stdexcept>

namespace margelo::nitro::renderer {

HybridViewController::HybridViewController() : _view(std::make_shared<HybridContainerView>()) {}

HybridViewSpecCxx HybridViewController::getView() {
  return HybridViewSpecCxx::fromNative(_view);
}

double HybridViewController::getKeyboardInset() {
  return 0;
}

template <typename Listener>
ListenerSubscription HybridViewController::subscribe(std::map<double, Listener>& listeners, const Listener& listener) {
  const double id = _nextListenerId++;
  listeners.emplace(id, listener);
  std::weak_ptr<HybridObject> weak = shared_from_this();
  auto* map = &listeners;
  return ListenerSubscription(Callback<void()>::make([weak, map, id] {
    if (auto self = weak.lock())
      map->erase(id);
  }));
}

ListenerSubscription HybridViewController::addOnKeyboardInsetChangedListener(const Callback<void(double)>& listener) {
  return subscribe(_keyboardListeners, listener);
}

ListenerSubscription HybridViewController::addOnSafeAreaInsetsChangedListener(const Callback<void(const EdgeInsets&)>& listener) {
  return subscribe(_safeAreaListeners, listener);
}

ListenerSubscription HybridViewController::addOnSizeChangedListener(const Callback<void(const Size&)>& listener) {
  return subscribe(_sizeListeners, listener);
}

// Key presses come from hardware keyboards, which HarmonyOS does not deliver here yet.
ListenerSubscription HybridViewController::addOnKeyPressedListener(const std::string&, const std::vector<ModifierKey>&,
                                                                   const Callback<void()>& onPress) {
  return subscribe(_keyListeners, onPress);
}

void HybridViewController::present(const HybridViewControllerSpecCxx&, bool, const Callback<void()>&) {
  throw std::runtime_error("Presenting view controllers is not supported on HarmonyOS yet.");
}

void HybridViewController::dismiss(bool, const Callback<void()>&) {
  throw std::runtime_error("Dismissing view controllers is not supported on HarmonyOS yet.");
}

void HybridViewController::resize(float width, float height) {
  NLNodeRef root = _view->layoutNode();
  NLSetWidth(root, width, NLPoint);
  NLSetHeight(root, height, NLPoint);
  NLLayoutIfNeeded(root);
  const Size size(width, height);
  // Listeners may unsubscribe while being told.
  auto listeners = _sizeListeners;
  for (auto& [id, listener] : listeners) {
    try {
      listener.callSync(size);
    } catch (...) {
      GlobalErrorHandler::reportError(ErrorSource::JSCallback, std::current_exception());
    }
  }
}

} // namespace margelo::nitro::renderer
