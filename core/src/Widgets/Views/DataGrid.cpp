#include "NovaUI3/Widgets/Views/DataGrid.h"
#include <algorithm>
#include <cmath>
#include "NovaUI3/Widgets/DataGrid.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

DataGridWidget::DataGridWidget()
    : UIElement(std::string(generated::DataGridGen::kTagName), ElementType::VStack) {}

void DataGridWidget::ResizeColumn(std::size_t colIdx, float newWidth) {
    if (colIdx >= m_columns.size()) return;
    m_columns[colIdx].width = std::clamp(newWidth, 40.0f, 1200.0f);
    MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint);
}

void DataGridWidget::SortByColumn(std::string_view key, bool ascending) {
    const std::string k(key);
    std::stable_sort(m_rows.begin(), m_rows.end(), [&](const Row& a, const Row& b) {
        const auto ita = a.find(k);
        const auto itb = b.find(k);
        const std::string va = (ita != a.end()) ? ita->second : "";
        const std::string vb = (itb != b.end()) ? itb->second : "";
        return ascending ? (va < vb) : (va > vb);
    });
    MarkDirty(DirtyFlags::Paint);
    m_onSortChanged.Broadcast(k, ascending);
}

std::pair<std::size_t, std::size_t> DataGridWidget::VisibleRowRange(float scrollY, float viewportH) const noexcept {
    if (m_rows.empty() || m_rowHeight <= 0.0f) return {0, 0};
    const float bodyH = std::max(0.0f, viewportH - m_headerHeight);
    const std::size_t start = static_cast<std::size_t>(std::max(0.0f, std::floor(scrollY / m_rowHeight)));
    const std::size_t count = static_cast<std::size_t>(std::ceil(bodyH / m_rowHeight)) + 1;
    return {std::min(start, m_rows.size()), std::min(m_rows.size(), start + count)};
}

bool DataGridWidget::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::DataGridGen::Props;
    if (name == Props::kRowHeight) { m_rowHeight = std::max(16.0f, VariantToFloat(Variant{std::string(evalVal)}, 32.0f)); return true; }
    if (name == Props::kHeaderHeight) { m_headerHeight = std::max(20.0f, VariantToFloat(Variant{std::string(evalVal)}, 36.0f)); return true; }
    return false;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(DataGrid, ::novaui3::DataGridWidget, "DataGrid")
