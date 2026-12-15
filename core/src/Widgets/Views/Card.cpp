#include "NovaUI3/Widgets/Views/Card.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Card.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

CardWidget::CardWidget()
    : UIElement(std::string(generated::CardGen::kTagName), ElementType::Border) {}

bool CardWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::CardGen::Props;
    if (name == Props::kTitle) { SetTitle(Utf8ToWide(evalVal)); return true; }
    if (name == Props::kSubtitle) { SetSubtitle(Utf8ToWide(evalVal)); return true; }
    if (name == Props::kElevated) {
        const std::string low = ToLower(evalVal);
        SetElevated(!(low == "false" || low == "0"));
        return true;
    }
    return false;
}

void CardWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    if (m_title.empty() && m_subtitle.empty()) return;
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const float padX = std::max(12.0f, s.padding.left);
    const float padY = std::max(10.0f, s.padding.top);

    if (!m_title.empty()) {
        CmdText t{};
        t.rect = Rect{r.x + padX, r.y + padY, std::max(1.0f, r.w - padX * 2.0f), s.fontSize + 6.0f};
        t.text = m_title;
        t.fontFamily = s.fontFamily;
        t.fontSize = s.fontSize + 1.0f;
        t.weight = FontWeight::SemiBold;
        t.color = s.color;
        t.singleLine = true;
        t.ellipsis = true;
        out.Push(std::move(t));
    }
    if (!m_subtitle.empty()) {
        CmdText st{};
        st.rect = Rect{r.x + padX, r.y + padY + s.fontSize + 8.0f, std::max(1.0f, r.w - padX * 2.0f), s.fontSize + 4.0f};
        st.text = m_subtitle;
        st.fontFamily = s.fontFamily;
        st.fontSize = std::max(11.0f, s.fontSize - 1.0f);
        st.color = sheet.ParseColorValue("var(--text-secondary)").value_or(s.color.WithAlphaMul(0.7f));
        st.singleLine = true;
        st.ellipsis = true;
        out.Push(std::move(st));
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Card, ::novaui3::CardWidget, "Card")
