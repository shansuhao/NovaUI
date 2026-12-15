#include "NovaUI3/Widgets/Views/StatusBar.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/StatusBar.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

StatusBarWidget::StatusBarWidget()
    : UIElement(std::string(generated::StatusBarGen::kTagName), ElementType::HStack) {}

bool StatusBarWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::StatusBarGen::Props;
    if (name == Props::kLeftText) { SetLeftText(Utf8ToWide(evalVal)); return true; }
    if (name == Props::kCenterText) { SetCenterText(Utf8ToWide(evalVal)); return true; }
    if (name == Props::kRightText) { SetRightText(Utf8ToWide(evalVal)); return true; }
    return false;
}

void StatusBarWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    const float pad = 12.0f;
    const float w = std::max(1.0f, r.w - pad * 2.0f);

    auto drawZone = [&](const std::wstring& txt, TextAlign align) {
        if (txt.empty()) return;
        CmdText ct{};
        ct.rect = Rect{r.x + pad, r.y, w, r.h};
        ct.text = txt;
        ct.fontFamily = s.fontFamily;
        ct.fontSize = s.fontSize;
        ct.color = s.color;
        ct.align = align;
        ct.singleLine = true;
        out.Push(std::move(ct));
    };
    drawZone(m_left, TextAlign::Left);
    drawZone(m_center, TextAlign::Center);
    drawZone(m_right, TextAlign::Right);
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(StatusBar, ::novaui3::StatusBarWidget, "StatusBar")
