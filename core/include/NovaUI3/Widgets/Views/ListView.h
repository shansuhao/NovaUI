#pragma once

#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class ListViewWidget : public UIElement {
public:
    ListViewWidget();

    void SetItemCount(std::size_t count) noexcept { m_totalCount = count; MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint); }
    void SetItemHeight(float px) noexcept { virtualItemHeight = (px > 8.0f ? px : 8.0f); }
    void SetMultiSelect(bool multi) noexcept { m_multiSelect = multi; }

    [[nodiscard]] std::size_t ItemCount() const noexcept { return m_totalCount; }
    [[nodiscard]] std::pair<std::size_t, std::size_t> VisibleRange(float scrollY, float viewportH, std::size_t overscan = 2) const noexcept;
    [[nodiscard]] const std::set<std::size_t>& SelectedIndices() const noexcept { return m_selected; }

    void SelectIndex(std::size_t index, bool ctrlDown = false, bool shiftDown = false);
    void MoveSelection(int delta);
    void ClearSelection();

    Delegate<const std::set<std::size_t>&>& OnSelectionChanged() noexcept { return m_onSelectionChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;

private:
    std::size_t m_totalCount{0};
    bool m_multiSelect{false};
    std::size_t m_anchorIndex{0};
    std::size_t m_focusIndex{0};
    std::set<std::size_t> m_selected;
    Delegate<const std::set<std::size_t>&> m_onSelectionChanged;
};

} // namespace novaui3
