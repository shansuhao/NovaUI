#pragma once

#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// SpinnerWidget (L1 Primitive): 8-dot fading circular activity indicator
// ============================================================================
class SpinnerWidget : public UIElement {
public:
    SpinnerWidget();

    void SetActive(bool active) noexcept { m_active = active; }
    [[nodiscard]] bool IsActive() const noexcept { return m_active; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    bool OnTickCustom(float dt) override;
    [[nodiscard]] bool HasCustomAnimation() const noexcept override { return m_active; }

private:
    bool m_active{true};
    float m_angleRad{0.0f};
};

} // namespace novaui3
