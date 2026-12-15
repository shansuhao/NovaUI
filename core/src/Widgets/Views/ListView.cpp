#include "NovaUI3/Widgets/Views/ListView.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/ListView.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

ListViewWidget::ListViewWidget()
    : UIElement(std::string(generated::ListViewGen::kTagName), ElementType::VirtualizingList) {
    interactive = true;
    focusable = true;
}

std::pair<std::size_t, std::size_t> ListViewWidget::VisibleRange(
    float scrollY, float viewportH, std::size_t overscan) const noexcept {
    if (m_totalCount == 0 || virtualItemHeight <= 0.0f) return {0, 0};
    const std::size_t first = static_cast<std::size_t>(std::max(0.0f, std::floor(scrollY / virtualItemHeight)));
    const std::size_t count = static_cast<std::size_t>(std::ceil(std::max(0.0f, viewportH) / virtualItemHeight)) + 1;
    const std::size_t start = (first > overscan) ? (first - overscan) : 0;
    const std::size_t end = std::min(m_totalCount, first + count + overscan);
    return {start, end};
}

void ListViewWidget::SelectIndex(std::size_t index, bool ctrlDown, bool shiftDown) {
    if (index >= m_totalCount) return;
    if (m_multiSelect && shiftDown && !m_selected.empty()) {
        const std::size_t lo = std::min(m_anchorIndex, index);
        const std::size_t hi = std::max(m_anchorIndex, index);
        m_selected.clear();
        for (std::size_t i = lo; i <= hi; ++i) m_selected.insert(i);
    } else if (m_multiSelect && ctrlDown) {
        if (m_selected.count(index)) m_selected.erase(index);
        else m_selected.insert(index);
        m_anchorIndex = index;
    } else {
        m_selected.clear();
        m_selected.insert(index);
        m_anchorIndex = index;
    }
    m_focusIndex = index;
    MarkDirty(DirtyFlags::Paint);
    m_onSelectionChanged.Broadcast(m_selected);
}

void ListViewWidget::MoveSelection(int delta) {
    if (m_totalCount == 0) return;
    const int next = std::clamp(static_cast<int>(m_focusIndex) + delta, 0, static_cast<int>(m_totalCount) - 1);
    SelectIndex(static_cast<std::size_t>(next), false, false);
}

void ListViewWidget::ClearSelection() {
    if (m_selected.empty()) return;
    m_selected.clear();
    MarkDirty(DirtyFlags::Paint);
    m_onSelectionChanged.Broadcast(m_selected);
}

bool ListViewWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::ListViewGen::Props;
    if (name == Props::kItemHeight) { SetItemHeight(VariantToFloat(Variant{std::string(evalVal)}, 32.0f)); return true; }
    if (name == Props::kMultiSelect) {
        const std::string low = ToLower(evalVal);
        SetMultiSelect(low == "true" || low == "1");
        return true;
    }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(ListView, ::novaui3::ListViewWidget, "ListView")
