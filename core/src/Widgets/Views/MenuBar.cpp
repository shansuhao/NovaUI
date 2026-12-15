#include "NovaUI3/Widgets/Views/MenuBar.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/MenuBar.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

MenuBarWidget::MenuBarWidget()
    : UIElement(std::string(generated::MenuBarGen::kTagName), ElementType::HStack) {
    interactive = true;
}

void MenuBarWidget::SetActiveMenu(int index) {
    if (index < -1 || index >= static_cast<int>(m_menus.size())) return;
    m_activeIndex = index;
    if (m_activeIndex >= 0) {
        m_onMenuActivated.Broadcast(m_activeIndex, m_menus[static_cast<std::size_t>(m_activeIndex)]);
    }
    MarkDirty(DirtyFlags::Paint);
}

bool MenuBarWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    if (name == generated::MenuBarGen::Props::kMenus) {
        SetMenus(SplitCsv(evalVal));
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(MenuBar, ::novaui3::MenuBarWidget, "MenuBar")
