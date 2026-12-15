#include "NovaUI3/Widgets/Panels/Grid.h"
#include <algorithm>
#include "NovaUI3/StringUtils.h"
#include "NovaUI3/Widgets/Grid.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace novaui3 {

GridPanel::GridPanel() : UIElement(std::string(generated::GridGen::kTagName), ElementType::Box) {}

std::vector<GridTrack> GridPanel::ParseTrackSpec(std::string_view spec) {
    std::vector<GridTrack> out;
    for (const auto& token : SplitCsv(spec)) {
        const std::string low = ToLower(token);
        if (low == "auto") {
            out.push_back(GridTrack{GridUnit::Auto, 0.0f});
        } else if (!low.empty() && low.back() == '*') {
            const std::string num = low.substr(0, low.size() - 1);
            const float weight = num.empty() ? 1.0f : std::max(0.01f, VariantToFloat(Variant{num}, 1.0f));
            out.push_back(GridTrack{GridUnit::Star, weight});
        } else {
            std::string num = low;
            if (num.ends_with("px")) num.resize(num.size() - 2);
            out.push_back(GridTrack{GridUnit::Pixel, std::max(0.0f, VariantToFloat(Variant{num}, 0.0f))});
        }
    }
    if (out.empty()) out.push_back(GridTrack{GridUnit::Star, 1.0f});
    return out;
}

int GridPanel::GetAttachedInt(const UIElement& el, const char* key, int fallback) {
    if (auto it = el.attachedProps.find(key); it != el.attachedProps.end()) {
        return static_cast<int>(VariantToFloat(it->second, static_cast<float>(fallback)));
    }
    if (auto it = el.params.find(key); it != el.params.end()) {
        return static_cast<int>(VariantToFloat(it->second, static_cast<float>(fallback)));
    }
    return fallback;
}

void GridPanel::SetColumns(std::string_view spec) { m_cols = ParseTrackSpec(spec); }
void GridPanel::SetRows(std::string_view spec) { m_rows = ParseTrackSpec(spec); }

bool GridPanel::ApplyXmlAttribute(
    std::string_view name, std::string_view evalVal, const StyleSheet& /*sheet*/) {
    using Props = generated::GridGen::Props;
    if (name == Props::kColumns || name == "ColumnDefinitions") {
        SetColumns(evalVal);
        return true;
    }
    if (name == Props::kRows || name == "RowDefinitions") {
        SetRows(evalVal);
        return true;
    }
    if (name == Props::kColumnGap) {
        m_colGap = VariantToFloat(Variant{std::string(evalVal)}, 0.0f);
        return true;
    }
    if (name == Props::kRowGap) {
        m_rowGap = VariantToFloat(Variant{std::string(evalVal)}, 0.0f);
        return true;
    }
    return false;
}

bool GridPanel::OnCustomArrange(const Rect& bounds, IRenderBackend* backend) {
    const auto& pad = resolvedStyle.padding;
    const float colGap = (m_colGap > 0.0f) ? m_colGap : resolvedStyle.gap;
    const float rowGap = (m_rowGap > 0.0f) ? m_rowGap : resolvedStyle.gap;
    const float innerX = bounds.x + pad.left;
    const float innerY = bounds.y + pad.top;
    const float innerW = std::max(0.0f, bounds.w - pad.left - pad.right);
    const float innerH = std::max(0.0f, bounds.h - pad.top - pad.bottom);

    const std::size_t nCols = m_cols.size();
    const std::size_t nRows = m_rows.size();
    std::vector<float> colSizes(nCols, 0.0f);
    std::vector<float> rowSizes(nRows, 0.0f);

    // 1. Seed fixed pixel tracks & measure Auto tracks from single-cell children
    for (std::size_t c = 0; c < nCols; ++c) {
        if (m_cols[c].unit == GridUnit::Pixel) colSizes[c] = m_cols[c].value;
    }
    for (std::size_t r = 0; r < nRows; ++r) {
        if (m_rows[r].unit == GridUnit::Pixel) rowSizes[r] = m_rows[r].value;
    }

    for (const auto& child : Children()) {
        if (!child || !child->visible) continue;
        const std::size_t col = static_cast<std::size_t>(std::clamp(GetAttachedInt(*child, "Grid.Column", 0), 0, static_cast<int>(nCols) - 1));
        const std::size_t row = static_cast<std::size_t>(std::clamp(GetAttachedInt(*child, "Grid.Row", 0), 0, static_cast<int>(nRows) - 1));
        const int colSpan = std::max(1, GetAttachedInt(*child, "Grid.ColumnSpan", 1));
        const int rowSpan = std::max(1, GetAttachedInt(*child, "Grid.RowSpan", 1));

        if (colSpan == 1 && m_cols[col].unit == GridUnit::Auto) {
            const float cw = (child->resolvedStyle.width > 0.0f) ? child->resolvedStyle.width : YGNodeLayoutGetWidth(child->YogaNode());
            colSizes[col] = std::max(colSizes[col], cw);
        }
        if (rowSpan == 1 && m_rows[row].unit == GridUnit::Auto) {
            const float ch = (child->resolvedStyle.height > 0.0f) ? child->resolvedStyle.height : YGNodeLayoutGetHeight(child->YogaNode());
            rowSizes[row] = std::max(rowSizes[row], ch);
        }
    }

    // 2. Distribute remaining space across Star tracks
    auto resolveStars = [](const std::vector<GridTrack>& tracks, std::vector<float>& sizes, float totalAvail, float gap) {
        const float totalGaps = (tracks.size() > 1) ? gap * static_cast<float>(tracks.size() - 1) : 0.0f;
        float used = totalGaps;
        float starSum = 0.0f;
        for (std::size_t i = 0; i < tracks.size(); ++i) {
            if (tracks[i].unit == GridUnit::Star) starSum += tracks[i].value;
            else used += sizes[i];
        }
        const float rem = std::max(0.0f, totalAvail - used);
        if (starSum > 0.0f) {
            for (std::size_t i = 0; i < tracks.size(); ++i) {
                if (tracks[i].unit == GridUnit::Star) {
                    sizes[i] = rem * (tracks[i].value / starSum);
                }
            }
        }
    };
    resolveStars(m_cols, colSizes, innerW, colGap);
    resolveStars(m_rows, rowSizes, innerH, rowGap);

    // 3. Prefix offsets
    std::vector<float> colX(nCols, innerX);
    for (std::size_t c = 1; c < nCols; ++c) colX[c] = colX[c - 1] + colSizes[c - 1] + colGap;
    std::vector<float> rowY(nRows, innerY);
    for (std::size_t r = 1; r < nRows; ++r) rowY[r] = rowY[r - 1] + rowSizes[r - 1] + rowGap;

    // 4. Arrange every child into its cell (supporting RowSpan & ColumnSpan)
    for (const auto& child : Children()) {
        if (!child || !child->visible) continue;
        const std::size_t col = static_cast<std::size_t>(std::clamp(GetAttachedInt(*child, "Grid.Column", 0), 0, static_cast<int>(nCols) - 1));
        const std::size_t row = static_cast<std::size_t>(std::clamp(GetAttachedInt(*child, "Grid.Row", 0), 0, static_cast<int>(nRows) - 1));
        const std::size_t colEnd = std::min(nCols, col + static_cast<std::size_t>(std::max(1, GetAttachedInt(*child, "Grid.ColumnSpan", 1))));
        const std::size_t rowEnd = std::min(nRows, row + static_cast<std::size_t>(std::max(1, GetAttachedInt(*child, "Grid.RowSpan", 1))));

        float cellW = 0.0f;
        for (std::size_t c = col; c < colEnd; ++c) {
            cellW += colSizes[c];
            if (c + 1 < colEnd) cellW += colGap;
        }
        float cellH = 0.0f;
        for (std::size_t r = row; r < rowEnd; ++r) {
            cellH += rowSizes[r];
            if (r + 1 < rowEnd) cellH += rowGap;
        }

        const auto& m = child->resolvedStyle.margin;
        Rect cellRect{
            colX[col] + m.left,
            rowY[row] + m.top,
            std::max(0.0f, cellW - m.left - m.right),
            std::max(0.0f, cellH - m.top - m.bottom)
        };
        child->ArrangeToRect(cellRect, backend);
    }
    return true;
}

} // namespace novaui3

NOVAUI_REGISTER_WIDGET(Grid, ::novaui3::GridPanel, "Grid")
