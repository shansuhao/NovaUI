#include "NovaUI3/HitTestGrid.h"
#include <algorithm>
#include <cmath>

namespace novaui3 {

void HitTestGrid::Reset(float viewportW, float viewportH) {
    m_viewportW = std::max(viewportW, 1.0f);
    m_viewportH = std::max(viewportH, 1.0f);
    m_entries.clear();
    m_largeOverlays.clear();
    m_dynamicEntries.clear();
    if (m_cells.size() != static_cast<std::size_t>(kCols) * kRows) {
        m_cells.resize(static_cast<std::size_t>(kCols) * kRows);
    } else {
        for (auto& bucket : m_cells) bucket.clear();
    }
}

void HitTestGrid::SetScrollOffset(std::uint16_t scrollContainerId, float offsetY) {
    m_scrollOffsets[scrollContainerId] = offsetY;
}

float HitTestGrid::GetScrollOffset(std::uint16_t scrollContainerId) const noexcept {
    if (scrollContainerId == 0) return 0.0f;
    auto it = m_scrollOffsets.find(scrollContainerId);
    return (it != m_scrollOffsets.end()) ? it->second : 0.0f;
}

void HitTestGrid::Register(const HitTestEntry& entry) {
    if (!entry.handle.Valid()) return;
    const auto idx = static_cast<std::uint32_t>(m_entries.size());
    m_entries.push_back(entry);

    // Fix #4: Dynamic transforming nodes tracked in compact list for inverse-transform hit test
    if (entry.dynamicHit) {
        m_dynamicEntries.push_back(idx);
        return;
    }

    // Fix #3: Overlays covering >25% of viewport bypass spatial grid (prevents grid storm!)
    const float viewportArea = m_viewportW * m_viewportH;
    const float entryArea    = std::max(0.0f, entry.clippedScreenBounds.w) * std::max(0.0f, entry.clippedScreenBounds.h);
    if (entryArea > viewportArea * 0.25f) {
        m_largeOverlays.push_back(idx);
        return;
    }

    // Insert into covered cells based on clippedScreenBounds (or scroll container viewport)
    const Rect r = entry.clippedScreenBounds;
    if (r.w <= 0.0f || r.h <= 0.0f) return;

    const float cellW = m_viewportW / static_cast<float>(kCols);
    const float cellH = m_viewportH / static_cast<float>(kRows);

    const auto minCol = static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::floor(r.x / cellW)), 0, static_cast<int>(kCols - 1)));
    const auto maxCol = static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::floor((r.x + r.w) / cellW)), 0, static_cast<int>(kCols - 1)));
    const auto minRow = static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::floor(r.y / cellH)), 0, static_cast<int>(kRows - 1)));
    const auto maxRow = static_cast<std::uint32_t>(std::clamp(static_cast<int>(std::floor((r.y + r.h) / cellH)), 0, static_cast<int>(kRows - 1)));

    for (std::uint32_t row = minRow; row <= maxRow; ++row) {
        for (std::uint32_t col = minCol; col <= maxCol; ++col) {
            m_cells[CellIndex(col, row)].push_back(idx);
        }
    }
}

bool HitTestGrid::TestEntry(const HitTestEntry& e, float sx, float sy) const noexcept {
    // Fix #2: Strict ClipRect verification first (never hit scrolled-out/clipped elements)
    if (!e.clippedScreenBounds.Contains(sx, sy)) return false;

    // Fix #1: Apply container scroll offset
    const float scrollY = GetScrollOffset(e.scrollContainerId);
    float testX = sx;
    float testY = sy + scrollY;

    // Fix #4: Inverse transform for DynamicHit animated elements (centered scale + translate)
    if (e.dynamicHit) {
        const float cx = e.logicalBounds.x + e.logicalBounds.w * 0.5f;
        const float cy = e.logicalBounds.y + e.logicalBounds.h * 0.5f;
        const float invScale = (std::fabs(e.scale) > 1e-4f) ? (1.0f / e.scale) : 1.0f;
        testX = cx + ((testX - e.translate.x) - cx) * invScale;
        testY = cy + ((testY - e.translate.y) - cy) * invScale;
    }

    return e.logicalBounds.Contains(testX, testY);
}

ElementHandle HitTestGrid::Query(float screenX, float screenY) const {
    if (screenX < 0.0f || screenY < 0.0f || screenX > m_viewportW || screenY > m_viewportH) {
        return ElementHandle{};
    }

    ElementHandle best{};
    std::int32_t bestZ = INT32_MIN;

    auto consider = [&](std::uint32_t idx) {
        const auto& e = m_entries[idx];
        if (e.zOrder >= bestZ && TestEntry(e, screenX, screenY)) {
            bestZ = e.zOrder;
            best  = e.handle;
        }
    };

    // 1. Check spatial grid bucket
    if (!m_cells.empty()) {
        const float cellW = m_viewportW / static_cast<float>(kCols);
        const float cellH = m_viewportH / static_cast<float>(kRows);
        const auto col = static_cast<std::uint32_t>(std::clamp(static_cast<int>(screenX / cellW), 0, static_cast<int>(kCols - 1)));
        const auto row = static_cast<std::uint32_t>(std::clamp(static_cast<int>(screenY / cellH), 0, static_cast<int>(kRows - 1)));
        for (std::uint32_t idx : m_cells[CellIndex(col, row)]) {
            consider(idx);
        }
    }

    // 2. Check >25% large overlays
    for (std::uint32_t idx : m_largeOverlays) {
        consider(idx);
    }

    // 3. Check DynamicHit animated elements
    for (std::uint32_t idx : m_dynamicEntries) {
        consider(idx);
    }

    return best;
}

} // namespace novaui3
