#pragma once

#include <string>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// BadgeWidget (L1 Primitive): Compact status pill or notification dot
// Supports semantic variants (accent/success/warning/danger) & Dot mode
// ============================================================================
class BadgeWidget : public UIElement {
public:
    BadgeWidget();

    void SetVariant(std::string_view variant);
    void SetDot(bool isDot) noexcept { m_isDot = isDot; }
    [[nodiscard]] bool IsDot() const noexcept { return m_isDot; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::string m_variant{"accent"};
    bool m_isDot{false};
};

} // namespace novaui3
