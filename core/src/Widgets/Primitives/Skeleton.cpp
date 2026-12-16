#include "NovaUI3/Widgets/Primitives/Skeleton.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Skeleton.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

SkeletonWidget::SkeletonWidget()
    : UIElement(std::string(generated::SkeletonGen::kTagName), ElementType::Box) {}

bool SkeletonWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::SkeletonGen::Props;
    const std::string low = ToLower(evalVal);
    if (name == Props::kShape) { m_circle = (low == "circle"); return true; }
    if (name == Props::kAnimated) { m_animated = !(low == "false" || low == "0"); return true; }
    return false;
}

bool SkeletonWidget::OnTickCustom(float dt) {
    if (!m_animated) return false;
    m_phase = std::fmod(m_phase + std::clamp(dt, 0.0f, 0.05f) * 0.9f, 1.0f);
    return true;
}

void SkeletonWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const float rad = m_circle
        ? std::clamp(std::min(r.w, r.h) * 0.28f, 6.0f, 14.0f)
        : std::max(4.0f, resolvedStyle.borderRadius);
    const Color base = sheet.ParseColorValue("var(--surface-placeholder)").value_or(Color(128, 128, 128, 32));
    const float pulse = 0.7f + 0.3f * std::sin(m_phase * 6.2831853f);
    out.Push(CmdRoundedRect{r, rad, base.WithAlphaMul(pulse), {}, 0.0f, {}, {}, {}});
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Skeleton, ::novaui3::SkeletonWidget, "Skeleton")
