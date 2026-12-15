#pragma once

#include <string_view>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// TextBlockWidget (L1 Primitive — Display Text with Wrap/Ellipsis semantics)
// Aliases: TextBlock, Text, Label
// ============================================================================
class TextBlockWidget : public UIElement {
public:
    TextBlockWidget();

    [[nodiscard]] bool Wrap() const noexcept { return m_wrap; }
    [[nodiscard]] int MaxLines() const noexcept { return m_maxLines; }
    [[nodiscard]] bool Ellipsis() const noexcept { return m_ellipsis; }

    void SetWrap(bool wrap) noexcept { m_wrap = wrap; }
    void SetMaxLines(int maxLines) noexcept { m_maxLines = maxLines; }
    void SetEllipsis(bool ellipsis) noexcept { m_ellipsis = ellipsis; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    bool m_wrap{false};
    int m_maxLines{0};
    bool m_ellipsis{true};
};

} // namespace novaui3
