#pragma once

#include <string_view>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ToggleButtonWidget : public UIElement {
public:
    ToggleButtonWidget();

    [[nodiscard]] bool IsChecked() const noexcept { return checked; }
    void SetChecked(bool value, bool notify = true);

    Delegate<bool>& OnToggled() noexcept { return m_onToggled; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnClickActivate() override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    Delegate<bool> m_onToggled;
};

} // namespace novaui3
