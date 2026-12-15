#include "NovaUI3/Widgets/Primitives/CheckBox.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/CheckBox.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

CheckBoxWidget::CheckBoxWidget() : UIElement("CheckBox", ElementType::Box) {
    interactive = true;
    focusable = true;
}

void CheckBoxWidget::SetCheckState(CheckState state, bool notify) {
    if (m_state == state) return;
    m_state = state;
    checked = (m_state == CheckState::Checked);
    params["checked"] = checked;
    if (notify) {
        m_onStateChanged.Broadcast(m_state);
    }
}

bool CheckBoxWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::CheckBoxGen::Props;
    if (name == Props::kIsThreeState || name == "ThreeState") {
        const std::string low = ToLower(evalVal);
        m_isThreeState = (low == "true" || low == "1");
        return true;
    }
    if (name == Props::kState) {
        const std::string low = ToLower(evalVal);
        if (low == "indeterminate") SetCheckState(CheckState::Indeterminate, false);
        else if (low == "checked" || low == "true" || low == "1") SetCheckState(CheckState::Checked, false);
        else SetCheckState(CheckState::Unchecked, false);
        return true;
    }
    return false;
}

bool CheckBoxWidget::OnClickActivate() {
    if (!enabled) return false;
    if (m_isThreeState) {
        if (m_state == CheckState::Unchecked) SetCheckState(CheckState::Checked);
        else if (m_state == CheckState::Checked) SetCheckState(CheckState::Indeterminate);
        else SetCheckState(CheckState::Unchecked);
    } else {
        SetCheckState(m_state == CheckState::Checked ? CheckState::Unchecked : CheckState::Checked);
    }
    return true;
}

void CheckBoxWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const float padLeft = s.padding.left;
    const float gap = (s.gap > 0.0f) ? s.gap : 8.0f;
    const float boxSz = std::clamp(s.fontSize + 3.0f, 14.0f, 20.0f);
    const float boxX = r.x + padLeft;
    const float boxY = r.y + (r.h - boxSz) * 0.5f;
    const Rect boxRect{boxX, boxY, boxSz, boxSz};

    const Color accent = sheet.ParseColorValue("var(--accent)").value_or(s.color);
    const Color onAccent = sheet.ParseColorValue("var(--text-on-accent)").value_or(Color(255, 255, 255, 255));
    const Color borderCol = focused
        ? sheet.ParseColorValue("var(--border-focus)").value_or(accent)
        : sheet.ParseColorValue("var(--border-subtle)").value_or(s.color.WithAlphaMul(0.35f));

    CmdRoundedRect box;
    box.rect = boxRect;
    box.radius = std::max(4.0f, s.borderRadius - 2.0f);
    box.fill = (m_state != CheckState::Unchecked) ? accent : Color::Transparent();
    box.borderWidth = (m_state != CheckState::Unchecked) ? 0.0f : 1.5f;
    box.borderColor = borderCol;
    out.Push(box);

    if (m_state == CheckState::Checked) {
        out.Push(CmdLine{Vec2{boxX + boxSz * 0.22f, boxY + boxSz * 0.52f}, Vec2{boxX + boxSz * 0.43f, boxY + boxSz * 0.72f}, 1.8f, onAccent});
        out.Push(CmdLine{Vec2{boxX + boxSz * 0.43f, boxY + boxSz * 0.72f}, Vec2{boxX + boxSz * 0.78f, boxY + boxSz * 0.30f}, 1.8f, onAccent});
    } else if (m_state == CheckState::Indeterminate) {
        out.Push(CmdLine{Vec2{boxX + boxSz * 0.25f, boxY + boxSz * 0.50f}, Vec2{boxX + boxSz * 0.75f, boxY + boxSz * 0.50f}, 1.8f, onAccent});
    }

    if (!text.empty()) {
        const float textX = boxX + boxSz + gap;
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

NOVAUI_REGISTER_WIDGET(CheckBox, ::novaui3::CheckBoxWidget, "CheckBox", {"Checkbox"})
