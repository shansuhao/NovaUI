#include "NovaUI3/Widgets/Primitives/ProgressBar.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ProgressBar.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ProgressBarWidget::ProgressBarWidget() : UIElement(std::string(generated::ProgressBarGen::kTagName), ElementType::Box) {}

void ProgressBarWidget::SetProgress(float value) noexcept {
    m_progress = std::clamp(value, 0.0f, 1.0f);
}

bool ProgressBarWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ProgressBarGen::Props;
    if (name == Props::kProgress) {
        SetProgress(VariantToFloat(Variant{std::string(evalVal)}, 0.0f));
        return true;
    }
    if (name == Props::kIndeterminate) {
        const std::string low = ToLower(evalVal);
        m_indeterminate = (low == "true" || low == "1");
        return true;
    }
    return false;
}

bool ProgressBarWidget::OnTickCustom(float dt) {
    if (!m_indeterminate) return false;
    m_phase = std::fmod(m_phase + std::clamp(dt, 0.0f, 0.05f) * 0.85f, 1.0f);
    return true;
}

void ProgressBarWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    if (r.w <= 1.0f || r.h <= 1.0f) return;

    const auto& s = resolvedStyle;
    const Color fillCol = (s.color.a > 0)
        ? s.color
        : sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    const float rad = (s.borderRadius > 0.0f) ? s.borderRadius : std::min(4.0f, r.h * 0.5f);

    if (m_indeterminate) {
        const float segW = std::max(16.0f, r.w * 0.30f);
        const float travel = r.w + segW;
        const float rawX = r.x - segW + travel * m_phase;
        const float x0 = std::max(r.x, rawX);
        const float x1 = std::min(r.x + r.w, rawX + segW);
        if (x1 > x0) {
            CmdRoundedRect bar;
            bar.rect = Rect{x0, r.y, x1 - x0, r.h};
            bar.radius = rad;
            bar.fill = fillCol;
            out.Push(bar);
        }
        return;
    }

    if (m_progress > 0.001f) {
        CmdRoundedRect bar;
        bar.rect = Rect{r.x, r.y, r.w * m_progress, r.h};
        bar.radius = rad;
        bar.fill = fillCol;
        out.Push(bar);
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ProgressBar, ::novaui3::ProgressBarWidget, "ProgressBar")
