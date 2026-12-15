#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class MenuBarWidget : public UIElement {
public:
    MenuBarWidget();

    void SetMenus(std::vector<std::string> menus) { m_menus = std::move(menus); MarkDirty(DirtyFlags::Paint); }
    [[nodiscard]] const std::vector<std::string>& Menus() const noexcept { return m_menus; }
    [[nodiscard]] int ActiveMenuIndex() const noexcept { return m_activeIndex; }
    void SetActiveMenu(int index);

    Delegate<int, const std::string&>& OnMenuActivated() noexcept { return m_onMenuActivated; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::vector<std::string> m_menus;
    int m_activeIndex{-1};
    Delegate<int, const std::string&> m_onMenuActivated;
};

} // namespace novaui3
