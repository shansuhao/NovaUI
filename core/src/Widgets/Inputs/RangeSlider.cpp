#include "NovaUI3/Widgets/Inputs/RangeSlider.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/Widgets/RangeSlider.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

RangeSliderWidget::RangeSliderWidget()
    : UIElement(std::string(generated::RangeSliderGen::kTagName), ElementType::Box) {
    interactive = true;
    focusable = true;
}

void RangeSliderWidget::SetBounds(float minVal, float maxVal) noexcept {
    m_min = minVal;
    m_max = (maxVal > minVal) ? maxVal : (minVal + 1.0f);
    m_low = std::clamp(m_low, m_min, m_max);
    m_high = std::clamp(m_high, m_low, m_max);
}

float RangeSliderWidget::Snap(float v) const noexcept {
    float c = std::clamp(v, m_min, m_max);
    if (m_step > 0.0f) c = std::clamp(m_min + std::round((c - m_min) / m_step) * m_step, m_min, m_max);
    return c;
}

void RangeSliderWidget::SetLow(float value, bool notify) {
    const float next = std::min(Snap(value), m_high);
    if (std::fabs(next - m_low) < 1e-5f) return;
    m_low = next;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onRangeChanged.Broadcast(m_low, m_high);
}

void RangeSliderWidget::SetHigh(float value, bool notify) {
    const float next = std::max(Snap(value), m_low);
    if (std::fabs(next - m_high) < 1e-5f) return;
    m_high = next;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onRangeChanged.Broadcast(m_low, m_high);
}

bool RangeSliderWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::RangeSliderGen::Props;
    if (name == Props::kMin) { SetBounds(VariantToFloat(Variant{std::string(evalVal)}, 0.0f), m_max); return true; }
    if (name == Props::kMax) { SetBounds(m_min, VariantToFloat(Variant{std::string(evalVal)}, 100.0f)); return true; }
    if (name == Props::kLow) { SetLow(VariantToFloat(Variant{std::string(evalVal)}, 20.0f), false); return true; }
    if (name == Props::kHigh) { SetHigh(VariantToFloat(Variant{std::string(evalVal)}, 80.0f), false); return true; }
    if (name == Props::kStep) { SetStep(VariantToFloat(Variant{std::string(evalVal)}, 0.0f)); return true; }
    return false;
}

void RangeSliderWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const float span = std::max(0.001f, m_max - m_min);
    const float t0 = (m_low - m_min) / span;
    const float t1 = (m_high - m_min) / span;
    const float knobD = 14.0f;
    const float trackY = r.y + (r.h - 4.0f) * 0.5f;
    const float trackX = r.x + knobD * 0.5f;
    const float trackW = std::max(1.0f, r.w - knobD);

    const Color trackCol = sheet.ParseColorValue("var(--track-bg)").value_or(Color(128, 128, 128, 48));
    const Color accentCol = sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    const Color thumbCol = sheet.ParseColorValue("var(--text-on-accent)").value_or(Color(255, 255, 255, 255));

    out.Push(CmdRoundedRect{Rect{trackX, trackY, trackW, 4.0f}, 2.0f, trackCol, {}, 0.0f, {}, {}, {}});
    out.Push(CmdRoundedRect{Rect{trackX + trackW * t0, trackY, std::max(2.0f, trackW * (t1 - t0)), 4.0f}, 2.0f, accentCol, {}, 0.0f, {}, {}, {}});

    for (float t : {t0, t1}) {
        CmdRoundedRect knob{};
        knob.rect = Rect{trackX + trackW * t - knobD * 0.5f, r.y + (r.h - knobD) * 0.5f, knobD, knobD};
        knob.radius = knobD * 0.5f;
        knob.fill = thumbCol;
        knob.borderWidth = 1.5f;
        knob.borderColor = accentCol;
        out.Push(knob);
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(RangeSlider, ::novaui3::RangeSliderWidget, "RangeSlider")
