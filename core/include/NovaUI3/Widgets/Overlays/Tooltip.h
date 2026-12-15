#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"
#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

class TooltipWidget : public UIElement {
public:
    TooltipWidget();

    void SetDelayMs(int ms) noexcept { m_delaySec = ms > 0 ? static_cast<float>(ms) / 1000.0f : 0.0f; }
    void SetHoverActive(bool hovering, OverlayHost& host);
    bool TickHover(float dt, OverlayHost& host);
    [[nodiscard]] bool IsShown() const noexcept { return m_shown; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    float m_delaySec{0.45f};
    float m_hoverElapsed{0.0f};
    bool m_hovering{false};
    bool m_shown{false};
    std::string m_placement{"top"};
    std::string m_overlayId{"tooltip_overlay"};
};

} // namespace novaui3
