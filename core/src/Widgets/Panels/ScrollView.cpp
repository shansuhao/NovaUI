#include "NovaUI3/Widgets/Panels/ScrollView.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ScrollView.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ScrollViewWidget::ScrollViewWidget()
    : UIElement(std::string(generated::ScrollViewGen::kTagName), ElementType::ScrollView) {}

void ScrollViewWidget::SetContentExtent(float contentW, float contentH) noexcept {
    const Rect r = LayoutRect();
    contentHeight = contentH;
    m_maxScrollX = std::max(0.0f, contentW - r.w);
    const float maxY = std::max(0.0f, contentHeight - r.h);
    m_scrollX = std::clamp(m_scrollX, 0.0f, m_maxScrollX);
    scrollOffsetY = std::clamp(scrollOffsetY, 0.0f, maxY);
    targetScrollOffsetY = scrollOffsetY;
}

void ScrollViewWidget::ScrollBy(float dx, float dy, bool notify) {
    ScrollTo(m_horizontalEnabled ? (m_scrollX + dx) : m_scrollX,
             m_verticalEnabled ? (scrollOffsetY + dy) : scrollOffsetY,
             notify);
}

void ScrollViewWidget::ScrollTo(float x, float y, bool notify) {
    const float maxY = std::max(0.0f, contentHeight - LayoutRect().h);
    const float nx = std::clamp(x, 0.0f, m_maxScrollX);
    const float ny = std::clamp(y, 0.0f, maxY);
    if (std::fabs(nx - m_scrollX) < 0.01f && std::fabs(ny - scrollOffsetY) < 0.01f) return;
    m_scrollX = nx;
    scrollOffsetY = ny;
    targetScrollOffsetY = ny;
    MarkDirty(DirtyFlags::Paint);
    if (notify) m_onScrolled.Broadcast(m_scrollX, scrollOffsetY);
}

bool ScrollViewWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ScrollViewGen::Props;
    const std::string low = ToLower(evalVal);
    if (name == Props::kHorizontalScroll) { m_horizontalEnabled = (low == "true" || low == "1"); return true; }
    if (name == Props::kVerticalScroll) { m_verticalEnabled = !(low == "false" || low == "0"); return true; }
    return false;
}

bool ScrollViewWidget::OnTickCustom(float dt) {
    if (std::fabs(m_velY) < 0.5f) {
        m_velY = 0.0f;
        return false;
    }
    ScrollBy(0.0f, m_velY * std::clamp(dt, 0.0f, 0.05f), true);
    m_velY *= std::pow(0.08f, std::clamp(dt, 0.0f, 0.05f));
    return true;
}

bool ScrollViewWidget::HasCustomAnimation() const noexcept {
    return std::fabs(m_velY) >= 0.5f;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ScrollView, ::novaui3::ScrollViewWidget, "ScrollView")
