#include "NovaUI3/Widgets/Overlays/Popover.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Popover.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

PopoverWidget::PopoverWidget()
    : UIElement(std::string(generated::PopoverGen::kTagName), ElementType::Border) {}

void PopoverWidget::Open(OverlayHost& host) {
    if (m_open) return;
    m_open = true;
    m_overlayId = id.empty() ? "popover_overlay" : ("pop_" + id);
    host.Push(m_overlayId, shared_from_this(), 260, false);
}

void PopoverWidget::Close(OverlayHost& host) {
    if (!m_open) return;
    m_open = false;
    host.Remove(m_overlayId);
    m_onClosed.Broadcast();
}

bool PopoverWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::PopoverGen::Props;
    if (name == Props::kPlacement) { m_placement = ToLower(evalVal); return true; }
    if (name == Props::kDismissOnOutside) {
        const std::string low = ToLower(evalVal);
        m_dismissOnOutside = !(low == "false" || low == "0");
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Popover, ::novaui3::PopoverWidget, "Popover", {"Flyout"})
