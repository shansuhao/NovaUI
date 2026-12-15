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

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(NavigationView, ::novaui3::NavigationViewWidget, "NavigationView")
