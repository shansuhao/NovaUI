#include "NovaUI3/Widgets/Primitives/RadioButton.h"
#include <algorithm>
#include "NovaUI3/Widgets/RadioButton.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

RadioButtonWidget::RadioButtonWidget() : UIElement("RadioButton", ElementType::Box) {
    interactive = true;
    focusable = true;
}

void RadioButtonWidget::Select(bool notify) {
    if (selected) return;
    // Enforce mutual exclusion among sibling RadioButtons in the same group
    if (UIElement* p = Parent()) {
        for (const auto& sibling : p->Children()) {
            if (sibling.get() == this) continue;
            if (auto* otherRadio = dynamic_cast<RadioButtonWidget*>(sibling.get())) {
                if (otherRadio->GroupName() == m_groupName && otherRadio->IsSelected()) {
                    otherRadio->Deselect(notify);
                }
            }
        }
    }
    selected = true;
    checked = true;
    params["selected"] = true;
    if (notify) m_onSelectedChanged.Broadcast(true);
}

void RadioButtonWidget::Deselect(bool notify) {
    if (!selected) return;
    selected = false;
    checked = false;
    params["selected"] = false;
    if (notify) m_onSelectedChanged.Broadcast(false);
}

bool RadioButtonWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::RadioButtonGen::Props::kGroupName || name == "Group") {
        m_groupName = std::string(evalVal);
        return true;
    }
    return false;
}

bool RadioButtonWidget::OnClickActivate() {
    if (!enabled) return false;
    Select(true);
    return true;
}

void RadioButtonWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const float padLeft = s.padding.left;
    const float gap = (s.gap > 0.0f) ? s.gap : 8.0f;
    const float outerD = std::clamp(s.fontSize + 3.0f, 14.0f, 20.0f);
    const float outerX = r.x + padLeft;
    const float outerY = r.y + (r.h - outerD) * 0.5f;

    const Color accent = sheet.ParseColorValue("var(--accent)").value_or(s.color);
    const Color onAccent = sheet.ParseColorValue("var(--text-on-accent)").value_or(Color(255, 255, 255, 255));
    const Color borderCol = (selected || focused)
        ? accent
        : sheet.ParseColorValue("var(--border-subtle)").value_or(s.color.WithAlphaMul(0.35f));

    CmdRoundedRect outer;
    outer.rect = Rect{outerX, outerY, outerD, outerD};
    outer.radius = outerD * 0.5f;
    outer.fill = selected ? accent : Color::Transparent();
    outer.borderWidth = selected ? 0.0f : 1.5f;
    outer.borderColor = borderCol;
    out.Push(outer);

    if (selected) {
        const float innerD = outerD * 0.375f;
        CmdRoundedRect dot;
        dot.rect = Rect{outerX + (outerD - innerD) * 0.5f, outerY + (outerD - innerD) * 0.5f, innerD, innerD};
        dot.radius = innerD * 0.5f;
        dot.fill = onAccent;
        out.Push(dot);
    }

    if (!text.empty()) {
        const float textX = outerX + outerD + gap;
        CmdText ct;
        ct.rect = Rect{textX, r.y, std::max(1.0f, r.x + r.w - textX - s.padding.right), r.h};
        ct.text = text;
        ct.fontFamily = s.fontFamily;
        ct.fontSize = s.fontSize;
        ct.weight = s.fontWeight;
        ct.align = TextAlign::Left;
        ct.color = s.color;
        ct.ellipsis = true;
        ct.singleLine = true;
        out.Push(std::move(ct));
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(RadioButton, ::novaui3::RadioButtonWidget, "RadioButton", {"Radio"})
