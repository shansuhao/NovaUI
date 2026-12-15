#include "NovaUI3/Widgets/Overlays/Drawer.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Drawer.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

DrawerWidget::DrawerWidget()
    : UIElement(std::string(generated::DrawerGen::kTagName), ElementType::Border) {}

void DrawerWidget::Open(OverlayHost& host) {
    if (m_open) return;
    m_open = true;
    m_overlayId = id.empty() ? "drawer_overlay" : ("drawer_" + id);
    host.Push(m_overlayId, shared_from_this(), 480, true);
    m_onOpenChanged.Broadcast(true);
}

void DrawerWidget::Close(OverlayHost& host) {
    if (!m_open) return;
    m_open = false;
    host.Remove(m_overlayId);
    m_onOpenChanged.Broadcast(false);
}

bool DrawerWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::DrawerGen::Props;
    if (name == Props::kEdge) { m_edge = ToLower(evalVal); return true; }
    if (name == Props::kSize) { m_size = std::max(120.0f, VariantToFloat(Variant{std::string(evalVal)}, 320.0f)); return true; }
    return false;
}

bool DrawerWidget::OnTickCustom(float dt) {
    const float target = m_open ? 1.0f : 0.0f;
    if (std::fabs(m_slideProgress - target) < 0.005f) {
        m_slideProgress = target;
        return false;
    }
    m_slideProgress += (target - m_slideProgress) * std::min(1.0f, std::clamp(dt, 0.0f, 0.05f) * 14.0f);
    return true;
}

bool DrawerWidget::HasCustomAnimation() const noexcept {
    const float target = m_open ? 1.0f : 0.0f;
    return std::fabs(m_slideProgress - target) >= 0.005f;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Drawer, ::novaui3::DrawerWidget, "Drawer")
