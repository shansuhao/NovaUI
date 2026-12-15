#pragma once

#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// IconWidget (L1 Primitive — Vector Monochrome Icon / Native Icon)
// ============================================================================
class IconWidget : public UIElement {
public:
    IconWidget();

    [[nodiscard]] float IconSize() const noexcept { return m_size; }
    void SetIconSize(float px) noexcept;

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    float m_size{16.0f};
};

} // namespace novaui3
