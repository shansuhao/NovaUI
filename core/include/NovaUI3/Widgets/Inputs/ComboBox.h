#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"
#include "NovaUI3/Widgets/OverlayHost.h"

namespace novaui3 {

class ComboBoxWidget : public UIElement {
public:
    ComboBoxWidget();

    void SetItems(std::vector<std::string> items);
    [[nodiscard]] const std::vector<std::string>& Items() const noexcept { return m_items; }
    [[nodiscard]] std::vector<std::string> FilteredItems() const;

    [[nodiscard]] int SelectedIndex() const noexcept { return m_selectedIndex; }
    [[nodiscard]] std::string SelectedItem() const;
    void SelectIndex(int index, bool notify = true);
    void MoveSelection(int delta, bool notify = true);

    void SetEditable(bool editable) noexcept { m_isEditable = editable; }
    void SetFilterText(std::string filter) { m_filterText = std::move(filter); }
    [[nodiscard]] bool IsOpen() const noexcept { return m_isOpen; }

    void OpenDropdown(OverlayHost& host);
    void CloseDropdown(OverlayHost& host);

    Delegate<int, const std::string&>& OnSelectionChanged() noexcept { return m_onSelectionChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    bool OnClickActivate() override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::vector<std::string> m_items;
    int m_selectedIndex{-1};
    bool m_isEditable{false};
    bool m_isOpen{false};
    std::string m_filterText;
    std::string m_overlayId;
    Delegate<int, const std::string&> m_onSelectionChanged;
};

} // namespace novaui3
