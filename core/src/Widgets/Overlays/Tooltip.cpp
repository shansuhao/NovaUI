#include "NovaUI3/Widgets/Overlays/Tooltip.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Tooltip.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

TooltipWidget::TooltipWidget()
    : UIElement(std::string(generated::TooltipGen::kTagName), ElementType::Box) {}

void TooltipWidget::SetHoverActive(bool hovering, OverlayHost& host) {
    m_hovering = hovering;
    if (!hovering) {
        m_hoverElapsed = 0.0f;
        if (m_shown) {
            m_shown = false;
            host.Remove(m_overlayId);
        }
    }
}

bool TooltipWidget::TickHover(float dt, OverlayHost& host) {
    if (!m_hovering || m_shown) return false;
    m_hoverElapsed += dt;
    if (m_hoverElapsed >= m_delaySec) {
        m_shown = true;
        m_overlayId = id.empty() ? "tooltip_overlay" : ("tip_" + id);
        auto bubble = std::make_shared<UIElement>("Text", ElementType::Text);
        bubble->text = text;
        host.Push(m_overlayId, std::move(bubble), 400, false);
        return true;
    }
    return false;
}

bool TooltipWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::TooltipGen::Props;
    if (name == Props::kDelayMs) {
        SetDelayMs(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 450.0f)));
        return true;
    }
    if (name == Props::kPlacement) { m_placement = ToLower(evalVal); return true; }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Tooltip, ::novaui3::TooltipWidget, "Tooltip")
