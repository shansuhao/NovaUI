#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Element.h"

namespace novaui3 {

struct RichSpan {
    std::wstring text;
    std::optional<Color> color;
    FontWeight weight{FontWeight::Regular};
    bool underline{false};
};

class RichTextWidget : public UIElement {
public:
    RichTextWidget();

    void AddSpan(RichSpan span);
    void ClearSpans() { m_spans.clear(); MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint); }
    [[nodiscard]] const std::vector<RichSpan>& Spans() const noexcept { return m_spans; }
    [[nodiscard]] std::wstring PlainText() const;

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::vector<RichSpan> m_spans;
};

} // namespace novaui3
