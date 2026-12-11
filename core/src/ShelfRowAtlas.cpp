#include "NovaUI3/ShelfRowAtlas.h"
#include <algorithm>

namespace novaui3 {

ShelfRowAtlas::ShelfRowAtlas(std::uint16_t width, std::uint16_t height, std::uint16_t padding)
    : m_width(std::max<std::uint16_t>(width, 64))
    , m_height(std::max<std::uint16_t>(height, 64))
    , m_padding(padding) {}

void ShelfRowAtlas::ResetEpoch() noexcept {
    m_shelves.clear();
    m_nextShelfY     = 0;
    m_allocatedCount = 0;
    ++m_epoch;
    if (m_epoch == 0) m_epoch = 1;
}

AtlasRegion ShelfRowAtlas::TryPack(std::uint16_t w, std::uint16_t h) {
    const std::uint32_t pw = static_cast<std::uint32_t>(w) + m_padding;
    const std::uint32_t ph = static_cast<std::uint32_t>(h) + m_padding;
    if (pw > m_width || ph > m_height) return {};

    // 1. Find best-fitting existing shelf (within 1.5x height tolerance to keep waste tiny)
    Shelf* bestShelf = nullptr;
    std::uint16_t bestWaste = 0xFFFFu;
    for (auto& s : m_shelves) {
        if (s.height >= ph && (static_cast<std::uint32_t>(s.cursorX) + pw <= m_width)) {
            const std::uint16_t waste = static_cast<std::uint16_t>(s.height - ph);
            if (waste < bestWaste && waste <= std::max<std::uint16_t>(8, h / 2)) {
                bestWaste = waste;
                bestShelf = &s;
            }
        }
    }

    if (bestShelf) {
        AtlasRegion r{bestShelf->cursorX, bestShelf->y, w, h, m_epoch, true};
        bestShelf->cursorX = static_cast<std::uint16_t>(bestShelf->cursorX + pw);
        ++m_allocatedCount;
        return r;
    }

    // 2. Open a new shelf if vertical space remains
    if (static_cast<std::uint32_t>(m_nextShelfY) + ph <= m_height) {
        Shelf s{};
        s.y       = m_nextShelfY;
        s.height  = static_cast<std::uint16_t>(ph);
        s.cursorX = static_cast<std::uint16_t>(pw);
        m_nextShelfY = static_cast<std::uint16_t>(m_nextShelfY + ph);
        m_shelves.push_back(s);
        ++m_allocatedCount;
        return AtlasRegion{0, s.y, w, h, m_epoch, true};
    }

    return {};
}

AtlasRegion ShelfRowAtlas::Allocate(std::uint16_t w, std::uint16_t h) {
    if (w == 0 || h == 0) return {};
    AtlasRegion reg = TryPack(w, h);
    if (reg.valid) return reg;

    // Atlas full -> atomic Epoch Reset & retry once
    ResetEpoch();
    return TryPack(w, h);
}

} // namespace novaui3
