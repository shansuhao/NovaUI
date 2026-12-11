#pragma once

#include <cstdint>
#include <vector>

namespace novaui3 {

struct AtlasRegion {
    std::uint16_t x{0};
    std::uint16_t y{0};
    std::uint16_t w{0};
    std::uint16_t h{0};
    std::uint32_t epoch{0};
    bool valid{false};
};

// ============================================================================
// ShelfRowAtlas (03-ARCHITECTURE-DESIGN §3: 2048x2048 R8 = 4MB VRAM)
// Packs glyphs/icons into height-bucketed horizontal shelves.
// When full, triggers atomic ResetEpoch() instead of fragmented LRU eviction!
// ============================================================================
class ShelfRowAtlas {
public:
    static constexpr std::uint16_t kDefaultSize = 2048;

    explicit ShelfRowAtlas(std::uint16_t width = kDefaultSize,
                           std::uint16_t height = kDefaultSize,
                           std::uint16_t padding = 1);

    // Allocates a glyph/icon region; if full, automatically triggers ResetEpoch() and retries once!
    [[nodiscard]] AtlasRegion Allocate(std::uint16_t w, std::uint16_t h);

    // Clears all shelves and increments epoch (invalidating stale cached UV references safely)
    void ResetEpoch() noexcept;

    [[nodiscard]] std::uint32_t CurrentEpoch() const noexcept { return m_epoch; }
    [[nodiscard]] std::size_t AllocatedCount() const noexcept { return m_allocatedCount; }
    [[nodiscard]] std::size_t VramBytesR8() const noexcept {
        return static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height);
    }

private:
    struct Shelf {
        std::uint16_t y{0};
        std::uint16_t height{0};
        std::uint16_t cursorX{0};
    };

    [[nodiscard]] AtlasRegion TryPack(std::uint16_t w, std::uint16_t h);

    std::uint16_t m_width{kDefaultSize};
    std::uint16_t m_height{kDefaultSize};
    std::uint16_t m_padding{1};
    std::uint16_t m_nextShelfY{0};
    std::uint32_t m_epoch{1};
    std::size_t m_allocatedCount{0};
    std::vector<Shelf> m_shelves;
};

} // namespace novaui3
