#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ToggleSwitchWidget : public UIElement {
public:
    ToggleSwitchWidget();

    [[nodiscard]] bool IsOn() const noexcept { return checked; }
    void SetOn(bool on, bool notify = true);

    Delegate<bool>& OnToggled() noexcept { return m_onToggled; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnClickActivate() override;
    bool OnTickCustom(float dt) override;
    bool HasCustomAnimation() const noexcept override;

private:
    std::wstring m_onText;
    std::wstring m_offText;
    Delegate<bool> m_onToggled;
};

} // namespace novaui3
