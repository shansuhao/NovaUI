#include "NovaUI3/Widgets/Primitives/Spinner.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Spinner.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

SpinnerWidget::SpinnerWidget() : UIElement(std::string(generated::SpinnerGen::kTagName), ElementType::Box) {}

bool SpinnerWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::SpinnerGen::Props::kActive) {
        const std::string low = ToLower(evalVal);
        m_active = !(low == "false" || low == "0");
        return true;
    }
    return false;
}

bool SpinnerWidget::OnTickCustom(float dt) {
    if (!m_active) return false;
    constexpr float kTwoPi = 6.2831853f;
    m_angleRad = std::fmod(m_angleRad + std::clamp(dt, 0.0f, 0.05f) * 5.2f, kTwoPi);
    return true;
}

void SpinnerWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    if (!m_active) return;
    const Rect r = LayoutRect();
    const float dim = std::min(r.w, r.h);
    if (dim < 6.0f) return;

    const Color baseCol = (resolvedStyle.color.a > 0)
        ? resolvedStyle.color
        : sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));

    const float cx = r.x + r.w * 0.5f;
    const float cy = r.y + r.h * 0.5f;
    const float radius = dim * 0.36f;
    const float dotD = std::max(2.5f, dim * 0.16f);

    constexpr int kDots = 8;
    constexpr float kStep = 6.2831853f / static_cast<float>(kDots);
    for (int i = 0; i < kDots; ++i) {
        const float a = m_angleRad - static_cast<float>(i) * kStep;
        const float alphaMul = 1.0f - static_cast<float>(i) * (0.82f / static_cast<float>(kDots));
        CmdRoundedRect dot;
        dot.rect = Rect{
            cx + std::cos(a) * radius - dotD * 0.5f,
            cy + std::sin(a) * radius - dotD * 0.5f,
            dotD,
            dotD
        };
        dot.radius = dotD * 0.5f;
        dot.fill = baseCol.WithAlphaMul(alphaMul);
        out.Push(dot);
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Spinner, ::novaui3::SpinnerWidget, "Spinner")
