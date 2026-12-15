#include "NovaUI3/Widgets/Primitives/Badge.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Badge.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

BadgeWidget::BadgeWidget() : UIElement(std::string(generated::BadgeGen::kTagName), ElementType::Box) {}

void BadgeWidget::SetVariant(std::string_view variant) {
    const std::string low = ToLower(variant);
    if (m_variant == low) return;
    classes.erase(std::remove(classes.begin(), classes.end(), m_variant), classes.end());
    m_variant = low;
    if (!m_variant.empty() && m_variant != "accent") {
        classes.push_back(m_variant);
    }
}

bool BadgeWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::BadgeGen::Props;
    if (name == Props::kVariant) {
        SetVariant(evalVal);
        return true;
    }
    if (name == Props::kDot) {
        const std::string low = ToLower(evalVal);
        m_isDot = (low == "true" || low == "1");
        return true;
    }
    return false;
}

void BadgeWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    if (m_isDot || text.empty()) return;
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    CmdText ct;
    ct.rect = r;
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

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Badge, ::novaui3::BadgeWidget, "Badge")
