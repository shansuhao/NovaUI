#pragma once

#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// WrapPanel (L2 Layout Panel): Flowing auto-wrapping horizontal/vertical layout
// ============================================================================
class WrapPanel : public UIElement {
public:
    WrapPanel();

    void SetHorizontal(bool horizontal) noexcept { m_horizontal = horizontal; }
    void SetGaps(float itemGap, float lineGap) noexcept {
        m_itemGap = itemGap;
        m_lineGap = lineGap;
    }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnCustomArrange(const Rect& bounds, IRenderBackend* backend) override;

private:
    bool m_horizontal{true};
    float m_itemGap{8.0f};
    float m_lineGap{8.0f};
};

} // namespace novaui3
