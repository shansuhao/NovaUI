#include "NovaUI3/Widgets/Inputs/NumberBox.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/NumberBox.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

NumberBoxWidget::NumberBoxWidget()
    : UIElement(std::string(generated::NumberBoxGen::kTagName), ElementType::Box) {
    interactive = true;
    focusable = true;
    FormatText();
}

void NumberBoxWidget::SetRange(double minVal, double maxVal) noexcept {
    m_min = minVal;
    m_max = (maxVal >= minVal) ? maxVal : minVal;
    m_value = std::clamp(m_value, m_min, m_max);
    FormatText();
}

void NumberBoxWidget::SetValue(double v, bool notify) {
    const double clamped = std::clamp(v, m_min, m_max);
    if (std::fabs(clamped - m_value) < 1e-9) return;
    m_value = clamped;
    FormatText();
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onValueChanged.Broadcast(m_value);
}

bool NumberBoxWidget::TryParseAndSet(std::string_view utf8, bool notify) {
    std::string s(utf8);
    char* endPtr = nullptr;
    const double parsed = std::strtod(s.c_str(), &endPtr);
    if (endPtr == s.c_str()) return false;
    SetValue(parsed, notify);
    return true;
}

void NumberBoxWidget::FormatText() {
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), "%.*f", m_precision, m_value);
    text = Utf8ToWide(buf);
}

bool NumberBoxWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::NumberBoxGen::Props;
    if (name == Props::kMin) { SetRange(std::strtod(std::string(evalVal).c_str(), nullptr), m_max); return true; }
    if (name == Props::kMax) { SetRange(m_min, std::strtod(std::string(evalVal).c_str(), nullptr)); return true; }
    if (name == Props::kStep) { SetStep(std::strtod(std::string(evalVal).c_str(), nullptr)); return true; }
    if (name == Props::kPrecision) { SetPrecision(std::atoi(std::string(evalVal).c_str())); return true; }
    if (name == Props::kValue) { SetValue(std::strtod(std::string(evalVal).c_str(), nullptr), false); return true; }
    return false;
}

void NumberBoxWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const float btnW = 20.0f;

    CmdText ct{};
    ct.rect = Rect{r.x + s.padding.left, r.y, std::max(1.0f, r.w - s.padding.left - btnW - 4.0f), r.h};
    ct.text = text;
    ct.fontFamily = s.fontFamily;
    ct.fontSize = s.fontSize;
    ct.weight = s.fontWeight;
    ct.align = TextAlign::Left;
    ct.color = s.color;
    ct.singleLine = true;
    out.Push(std::move(ct));

    const Color sep = sheet.ParseColorValue("var(--divider)").value_or(s.color.WithAlphaMul(0.2f));
    const float sx = r.x + r.w - btnW;
    out.Push(CmdLine{Vec2{sx, r.y + 3.0f}, Vec2{sx, r.y + r.h - 3.0f}, 1.0f, sep});
    out.Push(CmdLine{Vec2{sx + 2.0f, r.y + r.h * 0.5f}, Vec2{r.x + r.w - 2.0f, r.y + r.h * 0.5f}, 1.0f, sep});
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(NumberBox, ::novaui3::NumberBoxWidget, "NumberBox")
