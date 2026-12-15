#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// BorderPanel (L2 Layout Container — Decorated Box / Border Container)
// Aliases: Border, Box
// ============================================================================
class BorderPanel : public UIElement {
public:
    explicit BorderPanel(std::string tagName = "Border", ElementType elType = ElementType::Border);

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
};

} // namespace novaui3
