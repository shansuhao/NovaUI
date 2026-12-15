#include "NovaUI3/Widgets/Panels/WrapPanel.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/WrapPanel.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

WrapPanel::WrapPanel() : UIElement(std::string(generated::WrapPanelGen::kTagName), ElementType::Box) {}

bool WrapPanel::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::WrapPanelGen::Props;
    if (name == Props::kOrientation) {
        m_horizontal = (ToLower(evalVal) != "vertical");
        return true;
    }
    if (name == Props::kItemGap) {
        m_itemGap = VariantToFloat(Variant{std::string(evalVal)}, 8.0f);
        return true;
    }
    if (name == Props::kLineGap) {
        m_lineGap = VariantToFloat(Variant{std::string(evalVal)}, 8.0f);
        return true;
    }
    return false;
}

bool WrapPanel::OnCustomArrange(const Rect& bounds, IRenderBackend* backend) {
    const auto& pad = resolvedStyle.padding;
    const float innerX = bounds.x + pad.left;
    const float innerY = bounds.y + pad.top;
    const float innerW = std::max(0.0f, bounds.w - pad.left - pad.right);
    const float innerH = std::max(0.0f, bounds.h - pad.top - pad.bottom);

    float curMain = 0.0f;
    float curCross = 0.0f;
    float lineThickness = 0.0f;

    for (const auto& child : Children()) {
        if (!child || !child->visible) continue;
        const float cw = (child->resolvedStyle.width > 0.0f) ? child->resolvedStyle.width : YGNodeLayoutGetWidth(child->YogaNode());
        const float ch = (child->resolvedStyle.height > 0.0f) ? child->resolvedStyle.height : YGNodeLayoutGetHeight(child->YogaNode());

        if (m_horizontal) {
            if (curMain > 0.0f && curMain + cw > innerW + 0.5f) {
                curMain = 0.0f;
                curCross += lineThickness + m_lineGap;
                lineThickness = 0.0f;
            }
            child->ArrangeToRect(Rect{innerX + curMain, innerY + curCross, cw, ch}, backend);
            curMain += cw + m_itemGap;
            lineThickness = std::max(lineThickness, ch);
        } else {
            if (curMain > 0.0f && curMain + ch > innerH + 0.5f) {
                curMain = 0.0f;
                curCross += lineThickness + m_lineGap;
                lineThickness = 0.0f;
            }
            child->ArrangeToRect(Rect{innerX + curCross, innerY + curMain, cw, ch}, backend);
            curMain += ch + m_itemGap;
            lineThickness = std::max(lineThickness, cw);
        }
    }
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(WrapPanel, ::novaui3::WrapPanel, "WrapPanel")
