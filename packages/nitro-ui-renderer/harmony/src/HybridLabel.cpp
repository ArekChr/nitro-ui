#include <NitroUIRenderer/ArkUINodes.hpp>
#include <NitroUIRenderer/HarmonyDisplay.hpp>
#include <NitroModules/GlobalErrorHandler.hpp>
#include <NitroUIRenderer/HybridLabel.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <native_drawing/drawing_font_collection.h>
#include <native_drawing/drawing_text_declaration.h>
#include <stdexcept>

namespace margelo::nitro::renderer {

namespace {
  // ArkUI and the layout share the system font collection.
  OH_Drawing_FontCollection* systemFonts() {
    static OH_Drawing_FontCollection* collection = OH_Drawing_CreateSharedFontCollection();
    return collection;
  }

  int drawingWeight(FontWeight weight) {
    switch (weight) {
      case FontWeight::REGULAR:
        return FONT_WEIGHT_400;
      case FontWeight::MEDIUM:
        return FONT_WEIGHT_500;
      case FontWeight::SEMIBOLD:
        return FONT_WEIGHT_600;
      case FontWeight::BOLD:
        return FONT_WEIGHT_700;
    }
    return FONT_WEIGHT_400;
  }

  int drawingAlignment(const std::optional<TextAlignment>& alignment) {
    if (!alignment.has_value())
      return TEXT_ALIGN_START;
    switch (*alignment) {
      case TextAlignment::START:
        return TEXT_ALIGN_START;
      case TextAlignment::CENTER:
        return TEXT_ALIGN_CENTER;
      case TextAlignment::END:
        return TEXT_ALIGN_END;
      case TextAlignment::JUSTIFY:
        return TEXT_ALIGN_JUSTIFY;
    }
    return TEXT_ALIGN_START;
  }

  // Unconstrained text is laid out on one very long line.
  constexpr double unlimitedWidth = 1'000'000;
} // namespace

HybridLabel::HybridLabel(const std::optional<IOSTextRenderer>& iosRenderer)
    : HarmonyView(ARKUI_NODE_TEXT), _iosRenderer(iosRenderer.value_or(IOSTextRenderer::LABEL)) {
  setMeasure(measure);
  invalidate();
}

HybridLabel::~HybridLabel() {
  release();
}

void HybridLabel::release() {
  if (_typography != nullptr)
    OH_Drawing_DestroyTypography(_typography);
  if (_styledString != nullptr)
    OH_ArkUI_StyledString_Destroy(_styledString);
  if (_textStyle != nullptr)
    OH_Drawing_DestroyTextStyle(_textStyle);
  if (_typographyStyle != nullptr)
    OH_Drawing_DestroyTypographyStyle(_typographyStyle);
  _typography = nullptr;
  _styledString = nullptr;
  _textStyle = nullptr;
  _typographyStyle = nullptr;
  _layoutWidth = -1;
}

void HybridLabel::invalidate() {
  _needsRebuild = true;
  NLMarkDirty(layoutNode());
}

void HybridLabel::rebuildIfNeeded() {
  if (_needsRebuild)
    rebuild();
}

// For the layout's C callbacks, which an exception must not cross; the label then measures empty.
void HybridLabel::rebuildInLayout() noexcept {
  try {
    rebuildIfNeeded();
  } catch (...) {
    GlobalErrorHandler::reportError(ErrorSource::NativeCallback, std::current_exception());
  }
}

void HybridLabel::afterUpdate() {
  HarmonyView::afterUpdate();
  // Exactly sized labels are never measured, so the text is built here at the latest.
  rebuildIfNeeded();
}

void HybridLabel::rebuild() {
  const double density = harmonyDisplay().density;
  auto* typographyStyle = OH_Drawing_CreateTypographyStyle();
  OH_Drawing_SetTypographyTextAlign(typographyStyle, drawingAlignment(_textAlign));
  if (_numberOfLines > 0) {
    OH_Drawing_SetTypographyTextMaxLines(typographyStyle, static_cast<int>(_numberOfLines));
    if (_ellipsizeMode == EllipsizeMode::TAIL) {
      OH_Drawing_SetTypographyTextEllipsis(typographyStyle, "…");
      OH_Drawing_SetTypographyTextEllipsisModal(typographyStyle, ELLIPSIS_MODAL_TAIL);
    }
  }
  auto* textStyle = OH_Drawing_CreateTextStyle();
  OH_Drawing_SetTextStyleColor(textStyle, _color);
  OH_Drawing_SetTextStyleFontSize(textStyle, _fontSize * density);
  OH_Drawing_SetTextStyleFontWeight(textStyle, drawingWeight(_fontWeight));
  if (_font.has_value()) {
    const char* families[] = {_font->c_str()};
    OH_Drawing_SetTextStyleFontFamilies(textStyle, 1, families);
  }
  if (_lineHeight.has_value() && _fontSize > 0) {
    // Drawing takes the line height as a multiple of the font size.
    OH_Drawing_SetTextStyleFontHeight(textStyle, *_lineHeight / _fontSize);
    OH_Drawing_SetTextStyleHalfLeading(textStyle, true);
  }
  auto* styledString = OH_ArkUI_StyledString_Create(typographyStyle, systemFonts());
  if (styledString == nullptr) {
    OH_Drawing_DestroyTextStyle(textStyle);
    OH_Drawing_DestroyTypographyStyle(typographyStyle);
    throw std::runtime_error("Could not create the label's styled string.");
  }
  OH_ArkUI_StyledString_PushTextStyle(styledString, textStyle);
  OH_ArkUI_StyledString_AddText(styledString, _text.value_or("").c_str());
  OH_ArkUI_StyledString_PopTextStyle(styledString);

  // The node keeps drawing the old string until it gets the new one.
  arkui::setObject(node(), NODE_TEXT_CONTENT_WITH_STYLED_STRING, styledString);
  release();
  _typographyStyle = typographyStyle;
  _textStyle = textStyle;
  _styledString = styledString;
  _typography = OH_ArkUI_StyledString_CreateTypography(styledString);
  _needsRebuild = false;
  if (_typography == nullptr)
    throw std::runtime_error("Could not lay out the label's text.");
}

void HybridLabel::layoutTypography(double widthInPixels) {
  if (_typography == nullptr || widthInPixels == _layoutWidth)
    return;
  OH_Drawing_TypographyLayout(_typography, widthInPixels);
  _layoutWidth = widthInPixels;
}

NLSize HybridLabel::measure(void* context, float width, NLConstraintMode widthMode, float height, NLConstraintMode heightMode) {
  // The layout calls back with the HarmonyView it was registered on.
  // HarmonyView is a non-virtual base of HybridLabel, so the static cast is exact.
  auto* label = static_cast<HybridLabel*>(static_cast<HarmonyView*>(context));
  label->rebuildInLayout();
  const double density = harmonyDisplay().density;
  const bool hasWidth = widthMode != NLMeasureUndefined && std::isfinite(width);
  label->layoutTypography(hasWidth ? width * density : unlimitedWidth);
  if (label->_typography == nullptr)
    return {0, 0};
  float measuredWidth = static_cast<float>(std::ceil(OH_Drawing_TypographyGetLongestLine(label->_typography)) / density);
  float measuredHeight = static_cast<float>(std::ceil(OH_Drawing_TypographyGetHeight(label->_typography)) / density);
  if (widthMode == NLMeasureExactly)
    measuredWidth = width;
  else if (widthMode == NLMeasureAtMost)
    measuredWidth = std::min(measuredWidth, width);
  if (heightMode == NLMeasureExactly)
    measuredHeight = height;
  else if (heightMode == NLMeasureAtMost)
    measuredHeight = std::min(measuredHeight, height);
  return {measuredWidth, measuredHeight};
}

void HybridLabel::setFrame(const Frame& frame) {
  HarmonyView::setFrame(frame);
  rebuildInLayout();
  // Draw with line breaks for the final width, which can differ from the last measured one.
  layoutTypography(frame.width * harmonyDisplay().density);
}

std::optional<std::string> HybridLabel::getText() {
  return _text;
}
void HybridLabel::setText(const std::optional<std::string>& text) {
  _text = text;
  invalidate();
}
double HybridLabel::getColor() {
  return arkui::rgbaFromARGB(_color);
}
void HybridLabel::setColor(double color) {
  _color = arkui::argbFromRGBA(color);
  invalidate();
}
double HybridLabel::getFontSize() {
  return _fontSize;
}
void HybridLabel::setFontSize(double fontSize) {
  if (!std::isfinite(fontSize) || fontSize <= 0)
    throw std::invalid_argument("fontSize must be a positive number.");
  _fontSize = fontSize;
  invalidate();
}
FontWeight HybridLabel::getFontWeight() {
  return _fontWeight;
}
void HybridLabel::setFontWeight(FontWeight fontWeight) {
  _fontWeight = fontWeight;
  invalidate();
}
std::optional<std::string> HybridLabel::getFont() {
  return _font;
}
void HybridLabel::setFont(const std::optional<std::string>& font) {
  _font = font;
  invalidate();
}
std::optional<double> HybridLabel::getLineHeight() {
  return _lineHeight;
}
void HybridLabel::setLineHeight(const std::optional<double>& lineHeight) {
  if (lineHeight.has_value() && (!std::isfinite(*lineHeight) || *lineHeight <= 0))
    throw std::invalid_argument("lineHeight must be a positive number.");
  _lineHeight = lineHeight;
  invalidate();
}
std::optional<TextAlignment> HybridLabel::getTextAlign() {
  return _textAlign;
}
void HybridLabel::setTextAlign(const std::optional<TextAlignment>& textAlign) {
  _textAlign = textAlign;
  invalidate();
}
double HybridLabel::getNumberOfLines() {
  return _numberOfLines;
}
void HybridLabel::setNumberOfLines(double numberOfLines) {
  _numberOfLines = std::max(0.0, numberOfLines);
  invalidate();
}
EllipsizeMode HybridLabel::getEllipsizeMode() {
  return _ellipsizeMode;
}
void HybridLabel::setEllipsizeMode(EllipsizeMode ellipsizeMode) {
  _ellipsizeMode = ellipsizeMode;
  invalidate();
}
IOSTextRenderer HybridLabel::getIosRenderer() {
  return _iosRenderer;
}
double HybridLabel::getLineCount() {
  rebuildIfNeeded();
  if (_text.value_or("").empty() || _typography == nullptr || _layoutWidth < 0)
    return 0;
  return static_cast<double>(OH_Drawing_TypographyGetLineCount(_typography));
}

} // namespace margelo::nitro::renderer
