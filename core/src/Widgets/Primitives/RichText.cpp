#include "NovaUI3/Widgets/Primitives/RichText.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/RichText.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

RichTextWidget::RichTextWidget()
    : UIElement(std::string(generated::RichTextGen::kTagName), ElementType::Box) {}

void RichTextWidget::AddSpan(RichSpan span) {
    m_spans.push_back(std::move(span));
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

std::wstring RichTextWidget::PlainText() const {
    std::wstring out;
    for (const auto& sp : m_spans) out += sp.text;
    return out;
}

bool RichTextWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::RichTextGen::Props::kText) {
        m_spans.clear();
        AddSpan(RichSpan{Utf8ToWide(evalVal), std::nullopt, FontWeight::Regular, false});
        return true;
    }
    return false;
}

void RichTextWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    const Rect r = LayoutRect();
    const auto& s = resolvedStyle;
    float x = r.x;
    for (const auto& sp : m_spans) {
        const float estW = static_cast<float>(sp.text.size()) * (s.fontSize * 0.58f) + 2.0f;
        CmdText ct{};
        ct.rect = Rect{x, r.y, std::min(estW, std::max(1.0f, r.x + r.w - x)), r.h};
        ct.text = sp.text;
        ct.fontFamily = s.fontFamily;
        ct.fontSize = s.fontSize;
        ct.weight = sp.weight;
        ct.color = sp.color.value_or(s.color);
        ct.singleLine = true;
        out.Push(std::move(ct));
        if (sp.underline) {
            out.Push(CmdLine{Vec2{x, r.y + r.h - 2.0f}, Vec2{x + estW, r.y + r.h - 2.0f}, 1.0f, sp.color.value_or(s.color)});
        }
        x += estW;
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(RichText, ::novaui3::RichTextWidget, "RichText")
