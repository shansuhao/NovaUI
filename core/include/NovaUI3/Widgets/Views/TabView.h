#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class TabViewWidget : public UIElement {
public:
    TabViewWidget();

    void SetTabs(std::vector<std::string> tabs);
    void AddTab(std::string title);
    bool CloseTab(int index);
    void SelectTab(int index, bool notify = true);

    [[nodiscard]] const std::vector<std::string>& Tabs() const noexcept { return m_tabs; }
    [[nodiscard]] int SelectedIndex() const noexcept { return m_selectedIndex; }
    [[nodiscard]] bool Closable() const noexcept { return m_closable; }

    Delegate<int>& OnTabChanged() noexcept { return m_onTabChanged; }
    Delegate<int>& OnTabClosed() noexcept { return m_onTabClosed; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::vector<std::string> m_tabs;
    int m_selectedIndex{0};
    bool m_closable{false};
    Delegate<int> m_onTabChanged;
    Delegate<int> m_onTabClosed;
};

} // namespace novaui3
