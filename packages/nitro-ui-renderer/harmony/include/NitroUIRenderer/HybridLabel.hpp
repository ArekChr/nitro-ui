#pragma once

#include <NitroUIRenderer/HarmonyView.hpp>
#include <NitroUIRenderer/HybridLabelSpec.hpp>
#include <arkui/styled_string.h>
#include <native_drawing/drawing_text_typography.h>
#include <optional>
#include <string>

namespace margelo::nitro::renderer {
// A Text node drawn from a styled string. The layout measures the same typography that ArkUI draws,
// so a measured size always fits the drawn text.
class HybridLabel final : public HybridLabelSpec, public HarmonyView {
public:
  explicit HybridLabel(const std::optional<IOSTextRenderer>& iosRenderer);
  ~HybridLabel() override;

  std::optional<std::string> getText() override;
  void setText(const std::optional<std::string>& text) override;
  double getColor() override;
  void setColor(double color) override;
  double getFontSize() override;
  void setFontSize(double fontSize) override;
  FontWeight getFontWeight() override;
  void setFontWeight(FontWeight fontWeight) override;
  std::optional<std::string> getFont() override;
  void setFont(const std::optional<std::string>& font) override;
  std::optional<double> getLineHeight() override;
  void setLineHeight(const std::optional<double>& lineHeight) override;
  std::optional<TextAlignment> getTextAlign() override;
  void setTextAlign(const std::optional<TextAlignment>& textAlign) override;
  double getNumberOfLines() override;
  void setNumberOfLines(double numberOfLines) override;
  EllipsizeMode getEllipsizeMode() override;
  void setEllipsizeMode(EllipsizeMode ellipsizeMode) override;
  IOSTextRenderer getIosRenderer() override;
  double getLineCount() override;
  void setFrame(const Frame& frame) override;
  void afterUpdate() override;

protected:
  void densityChanged() override { invalidate(); }

public:

private:
  static NLSize measure(void* context, float width, NLConstraintMode widthMode, float height, NLConstraintMode heightMode);
  // Setters only mark the text dirty; it is rebuilt once before the next measure, frame or update end.
  void invalidate();
  void rebuildIfNeeded();
  void rebuildInLayout() noexcept;
  void rebuild();
  void release();
  void layoutTypography(double widthInPixels);

  std::optional<std::string> _text;
  uint32_t _color = 0xFF000000;
  double _fontSize = 17;
  FontWeight _fontWeight = FontWeight::REGULAR;
  std::optional<std::string> _font;
  std::optional<double> _lineHeight;
  std::optional<TextAlignment> _textAlign;
  double _numberOfLines = 0;
  EllipsizeMode _ellipsizeMode = EllipsizeMode::TAIL;
  IOSTextRenderer _iosRenderer;

  OH_Drawing_TypographyStyle* _typographyStyle = nullptr;
  OH_Drawing_TextStyle* _textStyle = nullptr;
  ArkUI_StyledString* _styledString = nullptr;
  OH_Drawing_Typography* _typography = nullptr;
  double _layoutWidth = -1;
  bool _needsRebuild = true;
};
} // namespace margelo::nitro::renderer
