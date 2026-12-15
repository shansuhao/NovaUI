#pragma once

#include <cstddef>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

class ToolBarWidget : public UIElement {
public:
    ToolBarWidget();

    [[nodiscard]] bool IsHorizontal() const noexcept { return m_horizontal; }
    [[nodiscard]] std::size_t OverflowCount() const noexcept { return m_overflowCount; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnCustomArrange(const Rect& bounds, IRenderBackend* backend) override;

private:
    bool m_horizontal{true};
    std::size_t m_overflowCount{0};
};

} // namespace novaui3
