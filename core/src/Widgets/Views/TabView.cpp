#include "NovaUI3/Widgets/Views/TabView.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/TabView.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

TabViewWidget::TabViewWidget()
    : UIElement(std::string(generated::TabViewGen::kTagName), ElementType::VStack) {
    interactive = true;
    focusable = true;
}

void TabViewWidget::SetTabs(std::vector<std::string> tabs) {
    m_tabs = std::move(tabs);
    m_selectedIndex = m_tabs.empty() ? -1 : std::clamp(m_selectedIndex, 0, static_cast<int>(m_tabs.size()) - 1);
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

void TabViewWidget::AddTab(std::string title) {
    m_tabs.push_back(std::move(title));
    if (m_selectedIndex < 0) m_selectedIndex = 0;
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

bool TabViewWidget::CloseTab(int index) {
    if (index < 0 || index >= static_cast<int>(m_tabs.size())) return false;
    m_tabs.erase(m_tabs.begin() + index);
    m_onTabClosed.Broadcast(index);
    if (m_tabs.empty()) m_selectedIndex = -1;
    else if (m_selectedIndex >= static_cast<int>(m_tabs.size())) m_selectedIndex = static_cast<int>(m_tabs.size()) - 1;
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    return true;
}

void TabViewWidget::SelectTab(int index, bool notify) {
    if (index < 0 || index >= static_cast<int>(m_tabs.size()) || index == m_selectedIndex) return;
    m_selectedIndex = index;
    for (std::size_t i = 0; i < Children().size(); ++i) {
        if (Children()[i]) Children()[i]->visible = (static_cast<int>(i) == m_selectedIndex);
    }
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    if (notify) m_onTabChanged.Broadcast(m_selectedIndex);
}

bool TabViewWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::TabViewGen::Props;
    if (name == Props::kTabs) { SetTabs(SplitCsv(evalVal)); return true; }
    if (name == Props::kSelectedIndex) {
        SelectTab(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 0.0f)), false);
        return true;
    }
    if (name == Props::kClosable) {
        const std::string low = ToLower(evalVal);
        m_closable = (low == "true" || low == "1");
        return true;
    }
    return false;
}

void TabViewWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    if (m_tabs.empty()) return;
    const Rect r = LayoutRect();
    const float tabH = 32.0f;
    const float tabW = std::min(140.0f, r.w / static_cast<float>(m_tabs.size()));
    const Color accent = sheet.ParseColorValue("var(--accent)").value_or(Color(10, 132, 255, 255));
    const Color muted = sheet.ParseColorValue("var(--text-secondary)").value_or(resolvedStyle.color.WithAlphaMul(0.65f));

    for (std::size_t i = 0; i < m_tabs.size(); ++i) {
        const bool active = (static_cast<int>(i) == m_selectedIndex);
        const float tx = r.x + static_cast<float>(i) * tabW;
        CmdText ct{};
        ct.rect = Rect{tx + 8.0f, r.y, std::max(1.0f, tabW - 16.0f), tabH};
        ct.text = Utf8ToWide(m_tabs[i]);
        ct.fontFamily = resolvedStyle.fontFamily;
        ct.fontSize = resolvedStyle.fontSize;
        ct.weight = active ? FontWeight::SemiBold : FontWeight::Regular;
        ct.align = TextAlign::Center;
        ct.color = active ? resolvedStyle.color : muted;
        ct.singleLine = true;
        ct.ellipsis = true;
        out.Push(std::move(ct));
        if (active) {
            out.Push(CmdRoundedRect{Rect{tx + 8.0f, r.y + tabH - 2.0f, std::max(8.0f, tabW - 16.0f), 2.0f}, 1.0f, accent, {}, 0.0f, {}, {}, {}});
        }
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(TabView, ::novaui3::TabViewWidget, "TabView")
