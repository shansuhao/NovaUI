#pragma once

#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// DockPanel (L2 Layout Panel): Edge docking (Left/Top/Right/Bottom) + LastChildFill
// ============================================================================
class DockPanel : public UIElement {
public:
    DockPanel();

    void SetLastChildFill(bool fill) noexcept { m_lastChildFill = fill; }
    [[nodiscard]] bool LastChildFill() const noexcept { return m_lastChildFill; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnCustomArrange(const Rect& bounds, IRenderBackend* backend) override;

private:
    static std::string GetDockEdge(const UIElement& child);
    bool m_lastChildFill{true};
};

} // namespace novaui3
