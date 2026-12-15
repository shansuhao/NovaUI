#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class TrayIconWidget : public UIElement {
public:
    TrayIconWidget();

    [[nodiscard]] const std::vector<std::string>& MenuItems() const noexcept { return m_menuItems; }
    void TriggerClick() { m_onActivated.Broadcast(); }
    void TriggerMenuItem(std::string_view itemId) { m_onMenuTriggered.Broadcast(std::string(itemId)); }

    Delegate<>& OnActivated() noexcept { return m_onActivated; }
    Delegate<const std::string&>& OnMenuTriggered() noexcept { return m_onMenuTriggered; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::vector<std::string> m_menuItems;
    Delegate<> m_onActivated;
    Delegate<const std::string&> m_onMenuTriggered;
};

} // namespace novaui3
