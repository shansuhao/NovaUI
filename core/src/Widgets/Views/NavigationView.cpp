#include "NovaUI3/Widgets/Views/NavigationView.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/NavigationView.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

NavigationViewWidget::NavigationViewWidget()
    : UIElement(std::string(generated::NavigationViewGen::kTagName), ElementType::HStack) {}

void NavigationViewWidget::SetItems(std::vector<std::string> items) {
    m_items = std::move(items);
    if (m_selectedKey.empty() && !m_items.empty()) m_selectedKey = m_items.front();
    MarkDirty(DirtyFlags::Paint);
}

void NavigationViewWidget::SelectKey(std::string_view key, bool notify) {
    if (m_selectedKey == key) return;
    m_selectedKey = std::string(key);
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onSelectionChanged.Broadcast(m_selectedKey);
}

bool NavigationViewWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::NavigationViewGen::Props;
    if (name == Props::kItems) { SetItems(SplitCsv(evalVal)); return true; }
    if (name == Props::kCompact) {
        const std::string low = ToLower(evalVal);
        SetCompact(low == "true" || low == "1");
        return true;
    }
    if (name == Props::kSelectedKey) { SelectKey(evalVal, false); return true; }
    return false;
}

void NavigationViewWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const Color accent = sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    const Color hover = sheet.ParseColorValue("var(--surface-hover)").value_or(Color(255, 255, 255, 20));
    const float itemH = 34.0f;
    for (std::size_t i = 0; i < m_items.size(); ++i) {
        const float y = r.y + 8.0f + static_cast<float>(i) * (itemH + 4.0f);
        if (y + itemH > r.y + r.h) break;
        const bool active = (m_items[i] == m_selectedKey);
        if (active) {
            out.Push(CmdRoundedRect{Rect{r.x + 6.0f, y, std::max(1.0f, r.w - 12.0f), itemH}, 6.0f, hover, {}, 0.0f, {}, {}, {}});
            out.Push(CmdRoundedRect{Rect{r.x + 6.0f, y + 8.0f, 3.0f, itemH - 16.0f}, 2.0f, accent, {}, 0.0f, {}, {}, {}});
        }
        CmdText ct{};
        ct.rect = Rect{r.x + 16.0f, y, std::max(1.0f, r.w - 24.0f), itemH};
        ct.text = Utf8ToWide(m_compact && !m_items[i].empty() ? m_items[i].substr(0, 1) : m_items[i]);
        ct.fontFamily = resolvedStyle.fontFamily;
        ct.fontSize = resolvedStyle.fontSize;
        ct.weight = active ? FontWeight::SemiBold : FontWeight::Regular;
        ct.color = resolvedStyle.color;
        ct.singleLine = true;
        ct.ellipsis = true;
        out.Push(std::move(ct));
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(NavigationView, ::novaui3::NavigationViewWidget, "NavigationView")
