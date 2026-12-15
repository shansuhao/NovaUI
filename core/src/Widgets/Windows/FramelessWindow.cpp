#include "NovaUI3/Widgets/Windows/FramelessWindow.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/FramelessWindow.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

FramelessWindowWidget::FramelessWindowWidget() {
    tag = std::string(generated::FramelessWindowGen::kTagName);
}

bool FramelessWindowWidget::HitTestCaption(float localX, float localY) const noexcept {
    const Rect r = LayoutRect();
    return localX >= 0.0f && localX <= r.w && localY >= 0.0f && localY <= m_titleBarHeight;
}

bool FramelessWindowWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& sheet) {
    using Props = generated::FramelessWindowGen::Props;
    if (name == Props::kBackdrop) { m_backdrop = ToLower(evalVal); return true; }
    if (name == Props::kTitleBarHeight) { m_titleBarHeight = VariantToFloat(Variant{std::string(evalVal)}, 36.0f); return true; }
    if (name == Props::kAeroSnap) {
        const std::string low = ToLower(evalVal);
        m_aeroSnap = !(low == "false" || low == "0");
        return true;
    }
    return WindowWidget::ApplyXmlAttribute(name, evalVal, sheet);
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(FramelessWindow, ::novaui3::FramelessWindowWidget, "FramelessWindow")
