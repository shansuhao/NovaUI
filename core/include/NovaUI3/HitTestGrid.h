#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>
#include "NovaUI3/Primitives.h"

namespace novaui3 {

struct HitTestEntry {
    ElementHandle handle{};
    Rect logicalBounds{};        // Unscrolled bounds inside container
    Rect clippedScreenBounds{};  // Effective visible clip rect in screen space
    std::uint16_t scrollContainerId{0};
    std::int32_t zOrder{0};

    // DynamicHit support for animated scale/translate elements
    bool dynamicHit{false};
    Vec2 translate{};
    float scale{1.0f};
};

// ============================================================================
// HitTestGrid (03-ARCHITECTURE-DESIGN §4.2 — All 4 Blind Spots Fixed)
//   1. ScrollContainerId offset table (O(1) scroll update, no grid rebuild)
//   2. Strict clippedScreenBounds check (zero ghost hits outside ScrollView)
//   3. >25% viewport overlays routed to m_largeOverlayElements linear list
//   4. DynamicHit inverse translate/scale transform before local bounds test
// ============================================================================
class HitTestGrid {
public:
    static constexpr std::uint32_t kCols = 48;
    static constexpr std::uint32_t kRows = 32;

    void Reset(float viewportW, float viewportH);
    void Register(const HitTestEntry& entry);

    // O(1) scroll container offset update without rebuilding grid cells
    void SetScrollOffset(std::uint16_t scrollContainerId, float offsetY);
    [[nodiscard]] float GetScrollOffset(std::uint16_t scrollContainerId) const noexcept;

    // Returns highest-zOrder visible hit element at screen (x, y)
    [[nodiscard]] ElementHandle Query(float screenX, float screenY) const;

    [[nodiscard]] std::size_t LargeOverlayCount() const noexcept { return m_largeOverlays.size(); }
    [[nodiscard]] std::size_t DynamicEntryCount() const noexcept { return m_dynamicEntries.size(); }

private:
    [[nodiscard]] bool TestEntry(const HitTestEntry& e, float sx, float sy) const noexcept;
    [[nodiscard]] std::uint32_t CellIndex(std::uint32_t col, std::uint32_t row) const noexcept {
        return row * kCols + col;
    }

    float m_viewportW{1280.0f};
    float m_viewportH{720.0f};
    std::vector<HitTestEntry> m_entries;
    std::vector<std::vector<std::uint32_t>> m_cells;
    std::vector<std::uint32_t> m_largeOverlays;
    std::vector<std::uint32_t> m_dynamicEntries;
    std::unordered_map<std::uint16_t, float> m_scrollOffsets;
};

} // namespace novaui3
