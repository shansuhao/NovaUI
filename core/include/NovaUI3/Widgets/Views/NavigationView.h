#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Element.h"

namespace novaui3 {

class NavigationViewWidget : public UIElement {
public:
    NavigationViewWidget();

    void SetItems(std::vector<std::string> items);
    void SetCompact(bool compact) noexcept { m_compact = compact; MarkDirty(DirtyFlags::Layout | DirtyFlags::Paint); }
    void ToggleCompact() noexcept { SetCompact(!m_compact); }
    void SelectKey(std::string_view key, bool notify = true);

    [[nodiscard]] bool IsCompact() const noexcept { return m_compact; }
    [[nodiscard]] const std::string& SelectedKey() const noexcept { return m_selectedKey; }
    [[nodiscard]] float RailWidth() const noexcept { return m_compact ? 48.0f : 220.0f; }

    Delegate<const std::string&>& OnSelectionChanged() noexcept { return m_onSelectionChanged; }

    bool ApplyXmlAttribute(std::string_view name, std::string_view evalVal, const StyleSheet& sheet) override;
    void PaintCustomContent(RenderCommandList& out, const StyleSheet& sheet) const override;

private:
    std::vector<std::string> m_items;
    std::string m_selectedKey;
    bool m_compact{false};
    Delegate<const std::string&> m_onSelectionChanged;
};

} // namespace novaui3
