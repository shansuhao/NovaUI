#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

class AppBarWidget : public UIElement {
public:
    AppBarWidget();

    [[nodiscard]] const std::string& Edge() const noexcept { return m_edge; }
    [[nodiscard]] float Thickness() const noexcept { return m_thickness; }
    [[nodiscard]] bool AutoHide() const noexcept { return m_autoHide; }
    [[nodiscard]] Rect ReservedBounds(float screenW, float screenH) const noexcept;

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::string m_edge{"top"};
    float m_thickness{40.0f};
    bool m_autoHide{false};
};

} // namespace novaui3
