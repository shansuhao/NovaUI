#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

struct HotkeySpec {
    bool ctrl{false};
    bool alt{false};
    bool shift{false};
    bool win{false};
    std::string key;
};

class GlobalHotkeyWidget : public UIElement {
public:
    GlobalHotkeyWidget();

    void SetShortcut(std::string_view shortcut);
    [[nodiscard]] const HotkeySpec& Spec() const noexcept { return m_spec; }
    void Trigger() { if (enabled) m_onTriggered.Broadcast(); }

    Delegate<>& OnTriggered() noexcept { return m_onTriggered; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    HotkeySpec m_spec{};
    Delegate<> m_onTriggered;
};

} // namespace novaui3
