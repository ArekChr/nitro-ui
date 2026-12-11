#include <NitroUIRenderer/ArkUINodes.hpp>
#include <NitroUIRenderer/HarmonyDisplay.hpp>
#include <NitroUIRenderer/HarmonyView.hpp>
#include <NitroUIRenderer/HybridAnimator.hpp>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace margelo::nitro::renderer {

HarmonyView::HarmonyView(ArkUI_NodeType type) : _node(arkui::api().createNode(type)), _layout(NLCreate(harmonyDisplay().density)) {
  if (_node == nullptr) {
    NLDestroy(_layout);
    throw std::runtime_error("Could not create an ArkUI node.");
  }
  NLSetFrameCallback(_layout, this, applyFrame);
}

HarmonyView::~HarmonyView() {
  for (const auto& child : _children) {
    arkui::api().removeChild(_node, child->_node);
    child->_parent.reset();
  }
  // JS owns the layout tree; unlink this node so no layout keeps a pointer to it.
  if (NLNodeRef parent = NLParent(_layout); parent != NLNullNode())
    NLRemoveChild(parent, _layout);
  while (NLChildCount(_layout) > 0)
    NLRemoveChild(_layout, NLFirstChild(_layout));
  NLDestroy(_layout);
  arkui::api().disposeNode(_node);
}

std::shared_ptr<HarmonyView> HarmonyView::fromSpec(const HybridViewSpecCxx& view) {
  auto native = std::dynamic_pointer_cast<HarmonyView>(view.getNativeObject());
  if (native == nullptr)
    throw std::invalid_argument("Expected a HarmonyOS view.");
  return native;
}

void HarmonyView::setMeasure(NLMeasureCallback measure) {
  NLSetMeasureCallback(_layout, this, measure);
}

void HarmonyView::applyFrame(void* context, float x, float y, float width, float height) {
  auto* view = static_cast<HarmonyView*>(context);
  view->setFrame(Frame(x, y, width, height));
}

std::optional<HybridViewSpecCxx> HarmonyView::getParent() {
  auto parent = _parent.lock();
  if (parent == nullptr)
    return std::nullopt;
  return HybridViewSpecCxx::fromNative(parent);
}

EdgeInsets HarmonyView::getSafeAreaInsets() {
  return EdgeInsets(0, 0, 0, 0);
}

double HarmonyView::getLayoutNodePtr() {
  static_assert(sizeof(uintptr_t) == sizeof(double));
  return std::bit_cast<double>(reinterpret_cast<uintptr_t>(_layout));
}

bool HarmonyView::getClipsToBounds() {
  return _clipsToBounds;
}

void HarmonyView::setClipsToBounds(bool clipsToBounds) {
  _clipsToBounds = clipsToBounds;
  arkui::setInt(_node, NODE_CLIP, clipsToBounds ? 1 : 0);
}

std::optional<double> HarmonyView::getBackgroundColor() {
  if (!_backgroundColor.has_value())
    return std::nullopt;
  return arkui::rgbaFromARGB(*_backgroundColor);
}

void HarmonyView::setBackgroundColor(const std::optional<double>& color) {
  if (!color.has_value()) {
    _backgroundColor.reset();
    arkui::api().resetAttribute(_node, NODE_BACKGROUND_COLOR);
    return;
  }
  const uint32_t argb = arkui::argbFromRGBA(*color);
  _backgroundColor = argb;
  arkui::setColor(_node, NODE_BACKGROUND_COLOR, argb);
}

double HarmonyView::getOpacity() {
  return _opacity;
}

void HarmonyView::setOpacity(double opacity) {
  _opacity = std::clamp(opacity, 0.0, 1.0);
  arkui::setFloats(_node, NODE_OPACITY, {static_cast<float>(_opacity)});
}

void HarmonyView::setHidden(bool hidden) {
  arkui::setInt(_node, NODE_VISIBILITY, hidden ? ARKUI_VISIBILITY_HIDDEN : ARKUI_VISIBILITY_VISIBLE);
}

std::optional<double> HarmonyView::getBorderWidth() {
  return _borderWidth;
}

void HarmonyView::setBorderWidth(const std::optional<double>& borderWidth) {
  _borderWidth = borderWidth;
  arkui::setFloats(_node, NODE_BORDER_WIDTH, {static_cast<float>(borderWidth.value_or(0))});
}

std::optional<double> HarmonyView::getBorderColor() {
  if (!_borderColor.has_value())
    return std::nullopt;
  return arkui::rgbaFromARGB(*_borderColor);
}

void HarmonyView::setBorderColor(const std::optional<double>& color) {
  if (!color.has_value()) {
    _borderColor.reset();
    arkui::api().resetAttribute(_node, NODE_BORDER_COLOR);
    return;
  }
  const uint32_t argb = arkui::argbFromRGBA(*color);
  _borderColor = argb;
  arkui::setColor(_node, NODE_BORDER_COLOR, argb);
}

double HarmonyView::getCornerRadius() {
  return _cornerRadius;
}

void HarmonyView::setCornerRadius(double cornerRadius) {
  _cornerRadius = std::max(0.0, cornerRadius);
  updateCorners();
}

std::vector<Corner> HarmonyView::getMaskedCorners() {
  return _maskedCorners;
}

void HarmonyView::setMaskedCorners(const std::vector<Corner>& maskedCorners) {
  _maskedCorners = maskedCorners;
  updateCorners();
}

void HarmonyView::updateCorners() {
  auto radius = [&](Corner corner) {
    const bool masked = std::find(_maskedCorners.begin(), _maskedCorners.end(), corner) != _maskedCorners.end();
    return masked ? static_cast<float>(_cornerRadius) : 0.0f;
  };
  arkui::setFloats(_node, NODE_BORDER_RADIUS,
                   {radius(Corner::TOPLEFT), radius(Corner::TOPRIGHT), radius(Corner::BOTTOMLEFT), radius(Corner::BOTTOMRIGHT)});
}

CornerCurve HarmonyView::getCornerCurve() {
  return _cornerCurve;
}

// ArkUI draws circular corners only; the value is kept so JS reads back what it set.
void HarmonyView::setCornerCurve(CornerCurve cornerCurve) {
  _cornerCurve = cornerCurve;
}

Point3D HarmonyView::getTranslation() {
  return _translation;
}

void HarmonyView::setTranslation(double x, double y, double z) {
  _translation = Point3D(x, y, z);
  arkui::setFloats(_node, NODE_TRANSLATE, {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
}

Point3D HarmonyView::getScale() {
  return _scale;
}

void HarmonyView::setScale(double x, double y, double z) {
  _scale = Point3D(x, y, z);
  arkui::setFloats(_node, NODE_SCALE, {static_cast<float>(x), static_cast<float>(y)});
}

double HarmonyView::getRotation() {
  return _rotation;
}

void HarmonyView::setRotation(double degrees) {
  _rotation = degrees;
  arkui::setFloats(_node, NODE_ROTATE, {0, 0, 1, static_cast<float>(degrees), 0});
}

Frame HarmonyView::getFrame() {
  return _frame;
}

Frame HarmonyView::getFrameInWindow() {
  double x = _frame.x + _translation.x;
  double y = _frame.y + _translation.y;
  for (auto parent = std::dynamic_pointer_cast<HarmonyView>(_parent.lock()); parent != nullptr;
       parent = std::dynamic_pointer_cast<HarmonyView>(parent->_parent.lock())) {
    x += parent->_frame.x + parent->_translation.x;
    y += parent->_frame.y + parent->_translation.y;
  }
  return Frame(x, y, _frame.width, _frame.height);
}

void HarmonyView::setFrame(const Frame& frame) {
  _frame = frame;
  arkui::setFloats(_node, NODE_POSITION, {static_cast<float>(frame.x), static_cast<float>(frame.y)});
  arkui::setFloats(_node, NODE_WIDTH, {static_cast<float>(frame.width)});
  arkui::setFloats(_node, NODE_HEIGHT, {static_cast<float>(frame.height)});
}

// Native children only: the JS renderer updates the layout tree itself after each native call.
void HarmonyView::detach(const std::shared_ptr<HarmonyView>& child) {
  auto parent = std::dynamic_pointer_cast<HarmonyView>(child->_parent.lock());
  if (parent == nullptr)
    return;
  arkui::api().removeChild(parent->_node, child->_node);
  std::erase(parent->_children, child);
  child->_parent.reset();
}

void HarmonyView::applyDensity(float density) {
  NLSetScale(_layout, density);
  densityChanged();
  for (const auto& child : _children)
    child->applyDensity(density);
}

void HarmonyView::assertCanAdopt(const std::shared_ptr<HarmonyView>& view) {
  for (HarmonyView* ancestor = this; ancestor != nullptr;
       ancestor = dynamic_cast<HarmonyView*>(ancestor->_parent.lock().get())) {
    if (ancestor == view.get())
      throw std::invalid_argument("A view cannot contain itself or one of its ancestors.");
  }
}

void HarmonyView::appendChild(const HybridViewSpecCxx& child) {
  auto view = fromSpec(child);
  assertCanAdopt(view);
  detach(view);
  arkui::api().addChild(_node, view->_node);
  view->_parent = shared_from_this();
  _children.push_back(view);
}

void HarmonyView::insertBefore(const HybridViewSpecCxx& child, const HybridViewSpecCxx& beforeChild) {
  auto view = fromSpec(child);
  auto before = fromSpec(beforeChild);
  if (view == before)
    return;
  if (std::find(_children.begin(), _children.end(), before) == _children.end())
    throw std::invalid_argument("insertBefore: the reference view is not a child of this view.");
  assertCanAdopt(view);
  detach(view);
  // Detaching may have moved the reference view's position in this list.
  auto position = std::find(_children.begin(), _children.end(), before);
  arkui::api().insertChildBefore(_node, view->_node, before->_node);
  view->_parent = shared_from_this();
  _children.insert(position, view);
}

void HarmonyView::removeChild(const HybridViewSpecCxx& child) {
  auto view = fromSpec(child);
  if (view->_parent.lock().get() != static_cast<HybridObject*>(this))
    throw std::invalid_argument("removeChild: the view is not a child of this view.");
  detach(view);
}

void HarmonyView::afterUpdate() {}

// Gestures are not delivered on HarmonyOS yet; the recognizers are kept so they stay alive with the view.
void HarmonyView::setGestureRecognizers(const std::optional<std::vector<HybridGestureRecognizerSpecCxx>>& gestureRecognizers) {
  _gestureRecognizers = gestureRecognizers;
}

bool HarmonyView::getIsUserInteractionEnabled() {
  return _isUserInteractionEnabled;
}

void HarmonyView::setIsUserInteractionEnabled(bool isUserInteractionEnabled) {
  _isUserInteractionEnabled = isUserInteractionEnabled;
  arkui::setInt(_node, NODE_HIT_TEST_BEHAVIOR, isUserInteractionEnabled ? ARKUI_HIT_TEST_MODE_DEFAULT : ARKUI_HIT_TEST_MODE_NONE);
}

// Animations are applied at once on HarmonyOS for now; the returned animator has already finished.
HybridAnimatorSpecCxx HarmonyView::animate(double, AnimationCurve, const Callback<void()>& animations) {
  animations.callSync();
  return HybridAnimatorSpecCxx::fromNative(std::make_shared<HybridAnimator>());
}

HybridAnimatorSpecCxx HarmonyView::animateSpring(double, double, const Callback<void()>& animations) {
  animations.callSync();
  return HybridAnimatorSpecCxx::fromNative(std::make_shared<HybridAnimator>());
}

} // namespace margelo::nitro::renderer
