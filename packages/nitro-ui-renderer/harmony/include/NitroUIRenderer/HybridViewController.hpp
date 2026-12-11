#pragma once

#include <NitroUIRenderer/HybridContainerView.hpp>
#include <NitroUIRenderer/HybridViewControllerSpec.hpp>
#include <NitroUIRenderer/ListenerSubscription.hpp>
#include <map>
#include <memory>

namespace margelo::nitro::renderer {
class HybridViewController final : public HybridViewControllerSpec {
public:
  HybridViewController();

  HybridViewSpecCxx getView() override;
  double getKeyboardInset() override;
  ListenerSubscription addOnKeyboardInsetChangedListener(const Callback<void(double)>& listener) override;
  ListenerSubscription addOnSafeAreaInsetsChangedListener(const Callback<void(const EdgeInsets&)>& listener) override;
  ListenerSubscription addOnSizeChangedListener(const Callback<void(const Size&)>& listener) override;
  void present(const HybridViewControllerSpecCxx& other, bool animated, const Callback<void()>& completion) override;
  void dismiss(bool animated, const Callback<void()>& completion) override;
  ListenerSubscription addOnKeyPressedListener(const std::string& key, const std::vector<ModifierKey>& modifiers,
                                               const Callback<void()>& onPress) override;

  const std::shared_ptr<HybridContainerView>& rootView() const noexcept {
    return _view;
  }
  // Sizes the root view to the window, lays it out and tells the size listeners.
  void resize(float width, float height);

private:
  template <typename Listener>
  ListenerSubscription subscribe(std::map<double, Listener>& listeners, const Listener& listener);

  std::shared_ptr<HybridContainerView> _view;
  std::map<double, Callback<void(const Size&)>> _sizeListeners;
  std::map<double, Callback<void(double)>> _keyboardListeners;
  std::map<double, Callback<void(const EdgeInsets&)>> _safeAreaListeners;
  std::map<double, Callback<void()>> _keyListeners;
  double _nextListenerId = 1;
};
} // namespace margelo::nitro::renderer
