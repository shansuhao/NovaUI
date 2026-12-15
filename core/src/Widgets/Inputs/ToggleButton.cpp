#include "NovaUI3/Widgets/Inputs/ToggleButton.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ToggleButton.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ToggleButtonWidget::ToggleButtonWidget()
    : UIElement(std::string(generated::ToggleButtonGen::kTagName), ElementType::Button) {
    interactive = true;
    focusable = true;
}

void ToggleButtonWidget::SetChecked(bool value, bool notify) {
    if (checked == value) return;
    checked = value;
    selected = value;
    params["checked"] = value;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onToggled.Broadcast(checked);
}

bool ToggleButtonWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::ToggleButtonGen::Props::kIsChecked) {
        const std::string low = ToLower(evalVal);
        SetChecked(low == "true" || low == "1", false);
        return true;
    }
    return false;
}

bool ToggleButtonWidget::OnClickActivate() {
    if (!enabled) return false;
    SetChecked(!checked, true);
    return true;
}

void ToggleButtonWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    if (checked) {
        CmdRoundedRect bg{};
        bg.rect = r;
        bg.radius = s.borderRadius;
        bg.fill = sheet.ParseColorValue("var(--accent)").value_or(s.color);
        out.Push(bg);
    }
    if (!text.empty() && Children().empty()) {
        CmdText ct{};
        ct.rect = Rect{r.x + s.padding.left, r.y, std::max(1.0f, r.w - s.padding.left - s.padding.right), r.h};
        ct.text = text;
        ct.fontFamily = s.fontFamily;
        ct.fontSize = s.fontSize;
        ct.weight = s.fontWeight;
        ct.align = TextAlign::Center;
        ct.color = checked
            ? sheet.ParseColorValue("var(--text-on-accent)").value_or(Color(255, 255, 255, 255))
            : s.color;
        ct.ellipsis = true;
        ct.singleLine = true;
        out.Push(std::move(ct));
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ToggleButton, ::novaui3::ToggleButtonWidget, "ToggleButton")
