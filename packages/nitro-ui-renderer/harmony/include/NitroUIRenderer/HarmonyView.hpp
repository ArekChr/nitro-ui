#pragma once

#include <NitroLayout/Layout.h>
#include <NitroUIRenderer/HybridViewSpec.hpp>
#include <NitroUIRenderer/EdgeInsets.hpp>
#include <NitroUIRenderer/Frame.hpp>
#include <NitroUIRenderer/HybridAnimatorSpecCxx.hpp>
#include <NitroUIRenderer/HybridGestureRecognizerSpecCxx.hpp>
#include <NitroUIRenderer/HybridViewSpecCxx.hpp>
#include <NitroUIRenderer/Point3D.hpp>
#include <arkui/native_node.h>
#include <memory>
#include <optional>
#include <vector>

namespace margelo::nitro::renderer {

// The View half of every HarmonyOS view: one ArkUI node placed by one layout node.
// Layout frames are in vp, which ArkUI positions and sizes take directly.
class HarmonyView : public virtual HybridViewSpec {
public:
  explicit HarmonyView(ArkUI_NodeType type);
  ~HarmonyView() override;

  ArkUI_NodeHandle node() const noexcept {
    return _node;
  }
  NLNodeRef layoutNode() const noexcept {
    return _layout;
  }
  static std::shared_ptr<HarmonyView> fromSpec(const HybridViewSpecCxx& view);

  std::optional<HybridViewSpecCxx> getParent() override;
  EdgeInsets getSafeAreaInsets() override;
  double getLayoutNodePtr() override;
  bool getClipsToBounds() override;
  void setClipsToBounds(bool clipsToBounds) override;
  std::optional<double> getBackgroundColor() override;
  void setBackgroundColor(const std::optional<double>& color) override;
  double getOpacity() override;
  void setOpacity(double opacity) override;
  void setHidden(bool hidden) override;
  std::optional<double> getBorderWidth() override;
  void setBorderWidth(const std::optional<double>& borderWidth) override;
  std::optional<double> getBorderColor() override;
  void setBorderColor(const std::optional<double>& color) override;
  double getCornerRadius() override;
  void setCornerRadius(double cornerRadius) override;
  std::vector<Corner> getMaskedCorners() override;
  void setMaskedCorners(const std::vector<Corner>& maskedCorners) override;
  CornerCurve getCornerCurve() override;
  void setCornerCurve(CornerCurve cornerCurve) override;
  Point3D getTranslation() override;
  void setTranslation(double x, double y, double z) override;
  Point3D getScale() override;
  void setScale(double x, double y, double z) override;
  double getRotation() override;
  void setRotation(double degrees) override;
  Frame getFrame() override;
  Frame getFrameInWindow() override;
  void setFrame(const Frame& frame) override;
  void appendChild(const HybridViewSpecCxx& child) override;
  void insertBefore(const HybridViewSpecCxx& child, const HybridViewSpecCxx& beforeChild) override;
  void removeChild(const HybridViewSpecCxx& child) override;
  void afterUpdate() override;
  void setGestureRecognizers(const std::optional<std::vector<HybridGestureRecognizerSpecCxx>>& gestureRecognizers) override;
  bool getIsUserInteractionEnabled() override;
  void setIsUserInteractionEnabled(bool isUserInteractionEnabled) override;
  HybridAnimatorSpecCxx animate(double duration, AnimationCurve curve, const Callback<void()>& animations) override;
  HybridAnimatorSpecCxx animateSpring(double duration, double dampingRatio, const Callback<void()>& animations) override;

protected:
  // Text views measure their content; containers are sized by their children and constraints.
  void setMeasure(NLMeasureCallback measure);

private:
  static void applyFrame(void* context, float x, float y, float width, float height);
  void detach(const std::shared_ptr<HarmonyView>& child);
  void assertCanAdopt(const std::shared_ptr<HarmonyView>& view);

public:
  // Applies a new display density to this view and its descendants.
  void applyDensity(float density);

protected:
  virtual void densityChanged() {}
  void updateCorners();

  ArkUI_NodeHandle _node;
  NLNodeRef _layout;
  std::weak_ptr<HybridObject> _parent;
  std::vector<std::shared_ptr<HarmonyView>> _children;
  std::optional<std::vector<HybridGestureRecognizerSpecCxx>> _gestureRecognizers;
  Frame _frame{0, 0, 0, 0};
  std::optional<uint32_t> _backgroundColor;
  std::optional<uint32_t> _borderColor;
  std::optional<double> _borderWidth;
  double _opacity = 1;
  double _cornerRadius = 0;
  std::vector<Corner> _maskedCorners{Corner::TOPLEFT, Corner::TOPRIGHT, Corner::BOTTOMLEFT, Corner::BOTTOMRIGHT};
  CornerCurve _cornerCurve = CornerCurve::CIRCULAR;
  Point3D _translation{0, 0, 0};
  Point3D _scale{1, 1, 1};
  double _rotation = 0;
  bool _clipsToBounds = false;
  bool _isUserInteractionEnabled = true;
};

} // namespace margelo::nitro::renderer
