#include "NovaUI3/Widgets/System/AppBar.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/AppBar.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

AppBarWidget::AppBarWidget()
    : UIElement(std::string(generated::AppBarGen::kTagName), ElementType::HStack) {}

Rect AppBarWidget::ReservedBounds(float screenW, float screenH) const noexcept {
    if (m_edge == "bottom") return Rect{0.0f, std::max(0.0f, screenH - m_thickness), screenW, m_thickness};
    if (m_edge == "left") return Rect{0.0f, 0.0f, m_thickness, screenH};
    if (m_edge == "right") return Rect{std::max(0.0f, screenW - m_thickness), 0.0f, m_thickness, screenH};
    return Rect{0.0f, 0.0f, screenW, m_thickness};
}

bool AppBarWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::AppBarGen::Props;
    if (name == Props::kEdge) { m_edge = ToLower(evalVal); return true; }
    if (name == Props::kThickness) { m_thickness = std::max(20.0f, VariantToFloat(Variant{std::string(evalVal)}, 40.0f)); return true; }
    if (name == Props::kAutoHide) {
        const std::string low = ToLower(evalVal);
        m_autoHide = (low == "true" || low == "1");
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(AppBar, ::novaui3::AppBarWidget, "AppBar")
