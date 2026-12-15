#pragma once

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "NovaUI3/Element.h"

namespace novaui3 {

// ============================================================================
// OverlayHost: Document-level Z-Order overlay layer (Adorner / PopupRoot)
// Prevents Dropdowns, Tooltips, Popovers, ContextMenus & Modals from clipping.
// ============================================================================
struct OverlayEntry {
    std::string id;
    std::shared_ptr<UIElement> element;
    int zOrder{0};
    bool modal{false};
};

class OverlayHost final {
public:
    void Push(std::string id, std::shared_ptr<UIElement> element, int zOrder = 100, bool modal = false);
    bool Remove(std::string_view id);
    void Clear();

    [[nodiscard]] bool Empty() const noexcept { return m_entries.empty(); }
    [[nodiscard]] bool HasModal() const noexcept;
    [[nodiscard]] std::size_t Count() const noexcept { return m_entries.size(); }
    [[nodiscard]] const std::vector<OverlayEntry>& Entries() const noexcept { return m_entries; }

    void LayoutAll(float viewportW, float viewportH, IRenderBackend* backend);
    void PaintAll(RenderCommandList& out, const StyleSheet& sheet, float viewportW, float viewportH) const;
    [[nodiscard]] std::shared_ptr<UIElement> HitTestTopMost(float x, float y) const;

private:
    std::vector<OverlayEntry> m_entries;
};

} // namespace novaui3
