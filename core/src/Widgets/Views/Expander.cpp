#include "NovaUI3/Widgets/Views/Expander.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Expander.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ExpanderWidget::ExpanderWidget()
    : UIElement(std::string(generated::ExpanderGen::kTagName), ElementType::VStack) {
    interactive = true;
    focusable = true;
}

void ExpanderWidget::SetExpanded(bool expanded, bool notify) {
    if (m_expanded == expanded) return;
    m_expanded = expanded;
    for (const auto& c : Children()) {
        if (c) c->visible = m_expanded;
    }
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    if (notify) m_onExpandedChanged.Broadcast(m_expanded);
}

bool ExpanderWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ExpanderGen::Props;
    if (name == Props::kHeader) { SetHeader(Utf8ToWide(evalVal)); return true; }
    if (name == Props::kIsExpanded) {
        const std::string low = ToLower(evalVal);
        SetExpanded(low == "true" || low == "1", false);
        m_animProgress = m_expanded ? 1.0f : 0.0f;
        return true;
    }
    return false;
}

bool ExpanderWidget::OnClickActivate() {
    if (!enabled) return false;
    SetExpanded(!m_expanded, true);
    return true;
}

bool ExpanderWidget::OnTickCustom(float dt) {
    const float target = m_expanded ? 1.0f : 0.0f;
    if (std::fabs(m_animProgress - target) < 0.005f) {
        m_animProgress = target;
        return false;
    }
    m_animProgress += (target - m_animProgress) * std::min(1.0f, std::clamp(dt, 0.0f, 0.05f) * 16.0f);
    return true;
}

bool ExpanderWidget::HasCustomAnimation() const noexcept {
    const float target = m_expanded ? 1.0f : 0.0f;
    return std::fabs(m_animProgress - target) >= 0.005f;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Expander, ::novaui3::ExpanderWidget, "Expander")
