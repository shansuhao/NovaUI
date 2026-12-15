#include "NovaUI3/Widgets/Primitives/Button.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Button.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ButtonWidget::ButtonWidget() : UIElement(std::string(generated::ButtonGen::kTagName), ElementType::Button) {
    interactive = true;
    focusable = true;
}

void ButtonWidget::SetVariant(std::string_view variant) {
    const std::string low = ToLower(variant);
    if (m_variant == low) return;
    // Remove previous variant class if present
    classes.erase(std::remove(classes.begin(), classes.end(), m_variant), classes.end());
    m_variant = low;
    if (!m_variant.empty() && m_variant != "secondary") {
        classes.push_back(m_variant);
    }
}

bool ButtonWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::ButtonGen::Props::kVariant) {
        SetVariant(evalVal);
        return true;
    }
    return false;
}

void ButtonWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    if (text.empty() || !Children().empty()) return;
    const auto& s = resolvedStyle;
    const Rect r = LayoutRect();
    CmdText ct;
    ct.rect = Rect{r.x + s.padding.left, r.y, std::max(1.0f, r.w - s.padding.left - s.padding.right), r.h};
    ct.text = text;
    ct.fontFamily = s.fontFamily;
    ct.fontSize = s.fontSize;
    ct.weight = s.fontWeight;
    ct.align = TextAlign::Center;
    ct.color = s.color;
    ct.ellipsis = true;
    ct.singleLine = true;
    out.Push(std::move(ct));
}

bool ButtonWidget::OnClickActivate() {
    if (!enabled) return false;
    m_onClicked.Broadcast();
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Button, ::novaui3::ButtonWidget, "Button")
