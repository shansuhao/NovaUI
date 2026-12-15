#include "NovaUI3/Widgets/Panels/SplitView.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/SplitView.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

SplitViewWidget::SplitViewWidget()
    : UIElement(std::string(generated::SplitViewGen::kTagName), ElementType::Box) {}

void SplitViewWidget::SetSplitRatio(float ratio, bool notify) {
    const float clamped = std::clamp(ratio, 0.05f, 0.95f);
    if (std::fabs(clamped - m_splitRatio) < 1e-4f) return;
    m_splitRatio = clamped;
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
    if (notify) m_onSplitChanged.Broadcast(m_splitRatio);
}

void SplitViewWidget::DragSplitterTo(float localCoord, bool notify) {
    const Rect r = LayoutRect();
    const float total = m_horizontal ? r.w : r.h;
    if (total <= 1.0f) return;
    const float clampedPx = std::clamp(localCoord, m_minPane, std::min(m_maxPane, total - m_minPane));
    SetSplitRatio(clampedPx / total, notify);
}

bool SplitViewWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::SplitViewGen::Props;
    if (name == Props::kOrientation) { m_horizontal = (ToLower(evalVal) != "vertical"); return true; }
    if (name == Props::kSplitRatio) {
        const float r = VariantToFloat(Variant{std::string(evalVal)}, 0.30f);
        m_defaultRatio = std::clamp(r, 0.05f, 0.95f);
        SetSplitRatio(m_defaultRatio, false);
        return true;
    }
    if (name == Props::kMinPaneSize) { m_minPane = VariantToFloat(Variant{std::string(evalVal)}, 80.0f); return true; }
    if (name == Props::kMaxPaneSize) { m_maxPane = VariantToFloat(Variant{std::string(evalVal)}, 600.0f); return true; }
    return false;
}

bool SplitViewWidget::OnCustomArrange(const Rect& bounds, IRenderBackend* backend) {
    const auto& kids = Children();
    if (kids.empty()) return true;

    const float total = m_horizontal ? bounds.w : bounds.h;
    const float maxFirst = std::max(m_minPane, std::min(m_maxPane, total - m_minPane - m_handleThickness));
    const float firstSize = std::clamp(total * m_splitRatio, m_minPane, maxFirst);
    const float secondSize = std::max(0.0f, total - firstSize - m_handleThickness);

    if (m_horizontal) {
        kids[0]->ArrangeToRect(Rect{bounds.x, bounds.y, firstSize, bounds.h}, backend);
        if (kids.size() > 1) {
            kids[1]->ArrangeToRect(Rect{bounds.x + firstSize + m_handleThickness, bounds.y, secondSize, bounds.h}, backend);
        }
    } else {
        kids[0]->ArrangeToRect(Rect{bounds.x, bounds.y, bounds.w, firstSize}, backend);
        if (kids.size() > 1) {
            kids[1]->ArrangeToRect(Rect{bounds.x, bounds.y + firstSize + m_handleThickness, bounds.w, secondSize}, backend);
        }
    }
    return true;
}

void SplitViewWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    const float total = m_horizontal ? r.w : r.h;
    const float firstSize = std::clamp(total * m_splitRatio, m_minPane, std::max(m_minPane, total - m_minPane));
    const Color handleCol = sheet.ParseColorValue("var(--divider)").value_or(Color(128, 128, 128, 48));
    CmdRoundedRect bar{};
    bar.rect = m_horizontal
        ? Rect{r.x + firstSize, r.y, m_handleThickness, r.h}
        : Rect{r.x, r.y + firstSize, r.w, m_handleThickness};
    bar.fill = handleCol;
    out.Push(bar);
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(SplitView, ::novaui3::SplitViewWidget, "SplitView")
