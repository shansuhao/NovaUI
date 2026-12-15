#include "NovaUI3/Widgets/Primitives/Divider.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Divider.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

DividerWidget::DividerWidget()
    : UIElement(std::string(generated::DividerGen::kTagName), ElementType::Divider) {}

bool DividerWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::DividerGen::Props;
    if (name == Props::kOrientation) {
        m_horizontal = (ToLower(evalVal) != "vertical");
        return true;
    }
    if (name == Props::kLabel) {
        SetLabel(Utf8ToWide(evalVal));
        return true;
    }
    return false;
}

void DividerWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect bounds = LayoutRect();
    const Color lineColor = resolvedStyle.background.a > 0
        ? resolvedStyle.background
        : sheet.ParseColorValue("var(--divider)").value_or(
              sheet.ParseColorValue("var(--border-subtle)").value_or(Color(128, 128, 128, 48)));

    if (!m_horizontal) {
        const float cx = bounds.x + bounds.w * 0.5f;
        out.Push(CmdLine{Vec2{cx, bounds.y}, Vec2{cx, bounds.y + bounds.h}, 1.0f, lineColor});
        return;
    }

    const float cy = bounds.y + bounds.h * 0.5f;
    if (m_label.empty()) {
        out.Push(CmdLine{Vec2{bounds.x, cy}, Vec2{bounds.x + bounds.w, cy}, 1.0f, lineColor});
        return;
    }

    const float labelW = std::min(bounds.w * 0.6f, static_cast<float>(m_label.size()) * (resolvedStyle.fontSize * 0.6f) + 16.0f);
    const float midL = bounds.x + (bounds.w - labelW) * 0.5f;
    const float midR = midL + labelW;

    out.Push(CmdLine{Vec2{bounds.x, cy}, Vec2{std::max(bounds.x, midL - 4.0f), cy}, 1.0f, lineColor});
    out.Push(CmdLine{Vec2{std::min(bounds.x + bounds.w, midR + 4.0f), cy}, Vec2{bounds.x + bounds.w, cy}, 1.0f, lineColor});

    CmdText txt{};
    txt.rect = Rect{midL, bounds.y, labelW, bounds.h};
    txt.text = m_label;
    txt.color = resolvedStyle.color;
    txt.fontFamily = resolvedStyle.fontFamily;
    txt.fontSize = resolvedStyle.fontSize;
    txt.weight = resolvedStyle.fontWeight;
    txt.align = TextAlign::Center;
    txt.ellipsis = true;
    txt.singleLine = true;
    out.Push(std::move(txt));
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Divider, ::novaui3::DividerWidget, "Divider")
