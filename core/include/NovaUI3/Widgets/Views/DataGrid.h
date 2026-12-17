#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

struct DataGridColumn {
    std::string key;
    std::string title;
    float width{120.0f};
    bool sortable{true};
};

class DataGridWidget : public UIElement {
public:
    using Row = std::unordered_map<std::string, std::string>;

    DataGridWidget();

    void SetColumns(std::vector<DataGridColumn> cols) { m_columns = std::move(cols); }
    void SetRows(std::vector<Row> rows) { m_rows = std::move(rows); MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint); }
    void ResizeColumn(std::size_t colIdx, float newWidth);
    void SortByColumn(std::string_view key, bool ascending);

    [[nodiscard]] const std::vector<DataGridColumn>& Columns() const noexcept { return m_columns; }
    [[nodiscard]] const std::vector<Row>& Rows() const noexcept { return m_rows; }
    [[nodiscard]] std::pair<std::size_t, std::size_t> VisibleRowRange(float scrollY, float viewportH) const noexcept;

    Delegate<const std::string&, bool>& OnSortChanged() noexcept { return m_onSortChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::vector<DataGridColumn> m_columns;
    std::vector<Row> m_rows;
    float m_rowHeight{32.0f};
    float m_headerHeight{36.0f};
    Delegate<const std::string&, bool> m_onSortChanged;
};

} // namespace novaui3
