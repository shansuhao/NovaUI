#include "NovaUI3/Widgets/Views/Breadcrumb.h"
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Breadcrumb.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

BreadcrumbWidget::BreadcrumbWidget()
    : UIElement(std::string(generated::BreadcrumbGen::kTagName), ElementType::HStack) {}

void BreadcrumbWidget::SetPath(std::string_view path) {
    std::vector<std::string> segs;
    std::size_t pos = 0;
    while (pos < path.size()) {
        const std::size_t sep = path.find_first_of("/\\", pos);
        const std::string_view part = (sep == std::string_view::npos) ? path.substr(pos) : path.substr(pos, sep - pos);
        if (!part.empty()) segs.emplace_back(part);
        if (sep == std::string_view::npos) break;
        pos = sep + 1;
    }
    SetSegments(std::move(segs));
}

void BreadcrumbWidget::SetSegments(std::vector<std::string> segments) {
    m_segments = std::move(segments);
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

std::vector<std::string> BreadcrumbWidget::DisplaySegments() const {
    if (static_cast<int>(m_segments.size()) <= m_maxVisible) return m_segments;
    std::vector<std::string> out;
    out.push_back(m_segments.front());
    out.emplace_back("...");
    const std::size_t tailCount = static_cast<std::size_t>(std::max(1, m_maxVisible - 2));
    for (std::size_t i = m_segments.size() - tailCount; i < m_segments.size(); ++i) {
        out.push_back(m_segments[i]);
    }
    return out;
}

void BreadcrumbWidget::ClickSegment(int index) {
    if (index < 0 || index >= static_cast<int>(m_segments.size())) return;
    m_onSegmentClicked.Broadcast(index, m_segments[static_cast<std::size_t>(index)]);
}

bool BreadcrumbWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::BreadcrumbGen::Props;
    if (name == Props::kPath) { SetPath(evalVal); return true; }
    if (name == Props::kSeparator) { m_separator = std::string(evalVal); return true; }
    if (name == Props::kMaxVisible) {
        SetMaxVisible(static_cast<int>(VariantToFloat(Variant{std::string(evalVal)}, 5.0f)));
        return true;
    }
    return false;
}

void BreadcrumbWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& /*sheet*/) const {
    const Rect r = LayoutRect();
    const auto segs = DisplaySegments();
    if (segs.empty()) return;
    std::string joined;
    for (std::size_t i = 0; i < segs.size(); ++i) {
        if (i > 0) joined += " " + m_separator + " ";
        joined += segs[i];
    }
    CmdText ct{};
    ct.rect = Rect{r.x + 8.0f, r.y, std::max(1.0f, r.w - 16.0f), r.h};
    ct.text = Utf8ToWide(joined);
    ct.fontFamily = resolvedStyle.fontFamily;
    ct.fontSize = resolvedStyle.fontSize;
    ct.color = resolvedStyle.color;
    ct.singleLine = true;
    ct.ellipsis = true;
    out.Push(std::move(ct));
}

void BreadcrumbWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const auto segs = DisplaySegments();
    if (segs.empty()) return;
    std::string line;
    for (std::size_t i = 0; i < segs.size(); ++i) {
        if (i > 0) line += " " + m_separator + " ";
        line += segs[i];
    }
    CmdText ct{};
    ct.rect = Rect{r.x + 8.0f, r.y, std::max(1.0f, r.w - 16.0f), r.h};
    ct.text = Utf8ToWide(line);
    ct.fontFamily = resolvedStyle.fontFamily;
    ct.fontSize = resolvedStyle.fontSize;
    ct.color = sheet.ParseColorValue("var(--text-primary)").value_or(resolvedStyle.color);
    ct.singleLine = true;
    ct.ellipsis = true;
    out.Push(std::move(ct));
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Breadcrumb, ::novaui3::BreadcrumbWidget, "Breadcrumb")
