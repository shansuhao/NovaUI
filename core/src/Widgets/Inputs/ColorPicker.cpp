#include "NovaUI3/Widgets/Inputs/ColorPicker.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ColorPicker.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ColorPickerWidget::ColorPickerWidget()
    : UIElement(std::string(generated::ColorPickerGen::kTagName), ElementType::Box) {
    interactive = true;
    focusable = true;
}

void ColorPickerWidget::SetHsv(float hueDeg, float sat, float val, float alpha, bool notify) {
    m_h = std::fmod(std::fmod(hueDeg, 360.0f) + 360.0f, 360.0f);
    m_s = std::clamp(sat, 0.0f, 1.0f);
    m_v = std::clamp(val, 0.0f, 1.0f);
    m_a = std::clamp(alpha, 0.0f, 1.0f);
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onColorChanged.Broadcast(ToColor());
}

bool ColorPickerWidget::SetFromHex(std::string_view hex, bool notify) {
    if (!hex.empty() && hex.front() == '#') hex.remove_prefix(1);
    if (hex.size() != 6) return false;
    unsigned int r = 0, g = 0, b = 0;
    auto parseHex2 = [](std::string_view s, unsigned int& out) {
        auto res = std::from_chars(s.data(), s.data() + s.size(), out, 16);
        return res.ec == std::errc{} && res.ptr == s.data() + s.size();
    };
    if (!parseHex2(hex.substr(0, 2), r) || !parseHex2(hex.substr(2, 2), g) || !parseHex2(hex.substr(4, 2), b)) return false;

    const float rf = r / 255.0f, gf = g / 255.0f, bf = b / 255.0f;
    const float cmax = std::max({rf, gf, bf});
    const float cmin = std::min({rf, gf, bf});
    const float delta = cmax - cmin;
    float h = 0.0f;
    if (delta > 1e-5f) {
        if (cmax == rf) h = 60.0f * std::fmod((gf - bf) / delta, 6.0f);
        else if (cmax == gf) h = 60.0f * (((bf - rf) / delta) + 2.0f);
        else h = 60.0f * (((rf - gf) / delta) + 4.0f);
    }
    const float s = (cmax > 1e-5f) ? (delta / cmax) : 0.0f;
    SetHsv(h, s, cmax, m_a, notify);
    return true;
}

Color ColorPickerWidget::ToColor() const noexcept {
    const float c = m_v * m_s;
    const float x = c * (1.0f - std::fabs(std::fmod(m_h / 60.0f, 2.0f) - 1.0f));
    const float m = m_v - c;
    float rf = 0.0f, gf = 0.0f, bf = 0.0f;
    if (m_h < 60.0f) { rf = c; gf = x; }
    else if (m_h < 120.0f) { rf = x; gf = c; }
    else if (m_h < 180.0f) { gf = c; bf = x; }
    else if (m_h < 240.0f) { gf = x; bf = c; }
    else if (m_h < 300.0f) { rf = x; bf = c; }
    else { rf = c; bf = x; }
    auto toByte = [](float f) { return static_cast<std::uint8_t>(std::clamp(std::round(f * 255.0f), 0.0f, 255.0f)); };
    return Color(toByte(rf + m), toByte(gf + m), toByte(bf + m), toByte(m_a));
}

std::string ColorPickerWidget::ToHex() const {
    const Color c = ToColor();
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", c.r, c.g, c.b);
    return buf;
}

bool ColorPickerWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ColorPickerGen::Props;
    if (name == Props::kHex) { SetFromHex(evalVal, false); return true; }
    if (name == Props::kAlpha) { m_a = std::clamp(VariantToFloat(Variant{std::string(evalVal)}, 1.0f), 0.0f, 1.0f); return true; }
    return false;
}

void ColorPickerWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const float sw = std::min(18.0f, std::max(10.0f, r.h - 10.0f));
    const Color borderCol = sheet.ParseColorValue("var(--border-subtle)").value_or(Color(255, 255, 255, 40));
    out.Push(CmdRoundedRect{Rect{r.x + 6.0f, r.y + (r.h - sw) * 0.5f, sw, sw}, 4.0f, ToColor(), {}, 1.0f, borderCol, {}, {}});
    CmdText ct{};
    ct.rect = Rect{r.x + sw + 12.0f, r.y, std::max(1.0f, r.w - sw - 18.0f), r.h};
    ct.text = Utf8ToWide(ToHex());
    ct.fontFamily = resolvedStyle.fontFamily;
    ct.fontSize = resolvedStyle.fontSize;
    ct.color = resolvedStyle.color;
    ct.singleLine = true;
    out.Push(std::move(ct));
}

void ColorPickerWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const Color border = sheet.ParseColorValue("var(--border-subtle)").value_or(Color(255, 255, 255, 40));
    out.Push(CmdRoundedRect{Rect{r.x + 2.0f, r.y + 2.0f, std::max(1.0f, r.w - 4.0f), std::max(1.0f, r.h - 4.0f)}, 6.0f, ToColor(), {}, 1.0f, border, {}, {}});
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ColorPicker, ::novaui3::ColorPickerWidget, "ColorPicker")
