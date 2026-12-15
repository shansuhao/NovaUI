#pragma once

#include <cstdint>
#include <string_view>
#include <vector>
#include "NovaUI3/Element.h"

namespace novaui3 {

enum class GridUnit : std::uint8_t {
    Pixel = 0,
    Star,
    Auto
};

struct GridTrack {
    GridUnit unit{GridUnit::Star};
    float value{1.0f};
};

// ============================================================================
// GridPanel (L2 Layout Panel — WPF-Grade 2D Grid)
// Supports Columns/Rows ("120, *, 2*, Auto"), RowGap/ColumnGap,
// and attached properties Grid.Row, Grid.Column, Grid.RowSpan, Grid.ColumnSpan.
// ============================================================================
class GridPanel : public UIElement {
public:
    GridPanel();

    void SetColumns(std::string_view spec);
    void SetRows(std::string_view spec);
    void SetGaps(float colGap, float rowGap) noexcept {
        m_colGap = colGap;
        m_rowGap = rowGap;
    }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnCustomArrange(const Rect& bounds, IRenderBackend* backend) override;

private:
    static std::vector<GridTrack> ParseTrackSpec(std::string_view spec);
    static int GetAttachedInt(const UIElement& el, const char* key, int fallback);

    std::vector<GridTrack> m_cols{{GridUnit::Star, 1.0f}};
    std::vector<GridTrack> m_rows{{GridUnit::Star, 1.0f}};
    float m_colGap{0.0f};
    float m_rowGap{0.0f};
};

} // namespace novaui3
