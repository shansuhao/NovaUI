#pragma once

#include <string>
#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// DividerWidget (L1 Primitive — Horizontal / Vertical Separator with Optional Label)
// ============================================================================
class DividerWidget : public UIElement {
public:
    DividerWidget();

    [[nodiscard]] bool IsHorizontal() const noexcept { return m_horizontal; }
    [[nodiscard]] const std::wstring& Label() const noexcept { return m_label; }

    void SetHorizontal(bool horizontal) noexcept { m_horizontal = horizontal; }
    void SetLabel(std::wstring label) { m_label = std::move(label); MarkDirty(DirtyFlags::Paint); }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    bool m_horizontal{true};
    std::wstring m_label;
};

} // namespace novaui3
