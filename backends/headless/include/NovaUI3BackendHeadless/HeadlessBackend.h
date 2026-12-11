#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"

namespace novaui3 {

// Deterministic UTF-8 ITextEngine for CI Headless Testing & Benchmarking
class HeadlessTextEngine final : public ITextEngine {
public:
    [[nodiscard]] Vec2 MeasureTextUtf8(std::string_view utf8, const TextStyleDesc& style, float maxWidth) override;
    [[nodiscard]] TextLayoutHandle CreateOrCacheLayout(
        std::string_view utf8, const TextStyleDesc& style, float maxWidth, float maxHeight) override;
    [[nodiscard]] std::uint32_t HitTestPoint(TextLayoutHandle handle, float localX, float localY) override;
    [[nodiscard]] Rect GetCaretRect(TextLayoutHandle handle, std::uint32_t utf8ByteOffset) override;

    void ReleaseLayout(TextLayoutHandle handle);
    [[nodiscard]] std::size_t CachedLayoutCount() const noexcept { return m_layouts.size(); }

private:
    struct LayoutEntry {
        std::string text;
        float fontSize{13.0f};
        Vec2 size{};
    };
    std::uint64_t m_nextId{1};
    std::unordered_map<std::uint64_t, LayoutEntry> m_layouts;
};

struct HeadlessFrameStats {
    std::uint64_t frameIndex{0};
    std::size_t commandCount{0};
    std::size_t textCommandCount{0};
    std::size_t totalUtf8Bytes{0};
};

// Consumes self-contained RenderSnapshot without any OS window or GPU driver
class HeadlessSnapshotConsumer {
public:
    HeadlessFrameStats Consume(const RenderSnapshot& snapshot) noexcept;
};

} // namespace novaui3
