#pragma once

#include <cstdint>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

enum class StackOrientation : std::uint8_t {
    Vertical = 0,
    Horizontal
};

// ============================================================================
// StackPanelWidget (L2 Layout Panel — Vertical / Horizontal Linear Stack)
// Aliases: StackPanel, VStack, HStack
// ============================================================================
class StackPanelWidget : public UIElement {
public:
    explicit StackPanelWidget(StackOrientation orientation = StackOrientation::Vertical);

    [[nodiscard]] StackOrientation Orientation() const noexcept { return m_orientation; }
    void SetOrientation(StackOrientation orientation) noexcept;

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    StackOrientation m_orientation{StackOrientation::Vertical};
};

} // namespace novaui3
