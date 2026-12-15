#include "NovaUI3/Widgets/Views/ToolBar.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ToolBar.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ToolBarWidget::ToolBarWidget()
    : UIElement(std::string(generated::ToolBarGen::kTagName), ElementType::HStack) {}

bool ToolBarWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::ToolBarGen::Props::kOrientation) {
        m_horizontal = (ToLower(evalVal) != "vertical");
        return true;
    }
    return false;
}

bool ToolBarWidget::OnCustomArrange(const Rect& bounds, IRenderBackend* backend) {
    float cursor = m_horizontal ? bounds.x : bounds.y;
    const float limit = m_horizontal ? (bounds.x + bounds.w) : (bounds.y + bounds.h);
    const float gap = resolvedStyle.gap > 0.0f ? resolvedStyle.gap : 4.0f;
    m_overflowCount = 0;

    for (const auto& c : Children()) {
        if (!c) continue;
        const float cw = c->resolvedStyle.width > 0.0f ? c->resolvedStyle.width : 28.0f;
        const float ch = c->resolvedStyle.height > 0.0f ? c->resolvedStyle.height : 28.0f;
        const float itemSpan = m_horizontal ? cw : ch;
        if (cursor + itemSpan > limit + 0.5f) {
            c->visible = false;
            ++m_overflowCount;
            continue;
        }
        c->visible = true;
        c->ArrangeToRect(m_horizontal ? Rect{cursor, bounds.y, cw, bounds.h} : Rect{bounds.x, cursor, bounds.w, ch}, backend);
        cursor += itemSpan + gap;
    }
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ToolBar, ::novaui3::ToolBarWidget, "ToolBar")
