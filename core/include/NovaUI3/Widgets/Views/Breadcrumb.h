#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class BreadcrumbWidget : public UIElement {
public:
    BreadcrumbWidget();

    void SetPath(std::string_view path);
    void SetSegments(std::vector<std::string> segments);
    void SetMaxVisible(int maxVis) noexcept { m_maxVisible = (maxVis < 2 ? 2 : maxVis); }
    void ClickSegment(int index);

    [[nodiscard]] const std::vector<std::string>& Segments() const noexcept { return m_segments; }
    [[nodiscard]] std::vector<std::string> DisplaySegments() const;

    Delegate<int, const std::string&>& OnSegmentClicked() noexcept { return m_onSegmentClicked; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::vector<std::string> m_segments;
    std::string m_separator{"/"};
    int m_maxVisible{5};
    Delegate<int, const std::string&> m_onSegmentClicked;
};

} // namespace novaui3
