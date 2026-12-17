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

void DataGridWidget::PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const {
    const Rect r = LayoutRect();
    if (r.w <= 1.0f || r.h <= 1.0f || m_columns.empty()) return;
    const Color headerBg = sheet.ParseColorValue("var(--surface-2)").value_or(Color(34, 37, 46, 255));
    const Color sepCol = sheet.ParseColorValue("var(--divider)").value_or(Color(128, 128, 128, 48));
    const Color fg = resolvedStyle.color;

    out.Push(CmdRoundedRect{Rect{r.x, r.y, r.w, m_headerHeight}, 4.0f, headerBg, {}, 0.0f, {}, {}, {}});
    float cx = r.x + 8.0f;
    for (const auto& col : m_columns) {
        CmdText ht{};
        ht.rect = Rect{cx, r.y, std::max(1.0f, col.width - 8.0f), m_headerHeight};
        ht.text = Utf8ToWide(col.title);
        ht.fontFamily = resolvedStyle.fontFamily;
        ht.fontSize = resolvedStyle.fontSize;
        ht.weight = FontWeight::SemiBold;
        ht.color = fg;
        ht.singleLine = true;
        ht.ellipsis = true;
        out.Push(std::move(ht));
        cx += col.width;
    }

    const auto [startRow, endRow] = VisibleRowRange(scrollOffsetY, r.h);
    for (std::size_t rowIdx = startRow; rowIdx < endRow; ++rowIdx) {
        const float ry = r.y + m_headerHeight + static_cast<float>(rowIdx - startRow) * m_rowHeight;
        if (ry + m_rowHeight > r.y + r.h + 1.0f) break;
        out.Push(CmdLine{Vec2{r.x, ry}, Vec2{r.x + r.w, ry}, 1.0f, sepCol});
        float rx = r.x + 8.0f;
        const auto& row = m_rows[rowIdx];
        for (const auto& col : m_columns) {
            if (auto it = row.find(col.key); it != row.end()) {
                CmdText cell{};
                cell.rect = Rect{rx, ry, std::max(1.0f, col.width - 8.0f), m_rowHeight};
                cell.text = Utf8ToWide(it->second);
                cell.fontFamily = resolvedStyle.fontFamily;
                cell.fontSize = resolvedStyle.fontSize;
                cell.color = fg;
                cell.singleLine = true;
                cell.ellipsis = true;
                out.Push(std::move(cell));
            }
            rx += col.width;
        }
    }
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(DataGrid, ::novaui3::DataGridWidget, "DataGrid")
