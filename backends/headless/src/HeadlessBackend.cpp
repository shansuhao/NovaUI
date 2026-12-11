#include "NovaUI3BackendHeadless/HeadlessBackend.h"
#include <algorithm>

namespace novaui3 {

Vec2 HeadlessTextEngine::MeasureTextUtf8(std::string_view utf8, const TextStyleDesc& style, float maxWidth) {
    const float charW = style.fontSize * 0.55f;
    const float rawW = static_cast<float>(utf8.size()) * charW;
    return Vec2{std::min(rawW, maxWidth), style.fontSize * 1.35f};
}

TextLayoutHandle HeadlessTextEngine::CreateOrCacheLayout(
    std::string_view utf8, const TextStyleDesc& style, float maxWidth, float /*maxHeight*/) {
    const Vec2 sz = MeasureTextUtf8(utf8, style, maxWidth);
    const std::uint64_t id = m_nextId++;
    m_layouts.emplace(id, LayoutEntry{std::string(utf8), style.fontSize, sz});
    return TextLayoutHandle{id};
}

std::uint32_t HeadlessTextEngine::HitTestPoint(TextLayoutHandle handle, float localX, float /*localY*/) {
    auto it = m_layouts.find(handle.id);
    if (it == m_layouts.end() || localX <= 0.0f) return 0u;
    const float charW = std::max(it->second.fontSize * 0.55f, 1.0f);
    const auto idx = static_cast<std::size_t>(localX / charW);
    return static_cast<std::uint32_t>(std::min(idx, it->second.text.size()));
}

Rect HeadlessTextEngine::GetCaretRect(TextLayoutHandle handle, std::uint32_t utf8ByteOffset) {
    auto it = m_layouts.find(handle.id);
    if (it == m_layouts.end()) return {};
    const float charW = it->second.fontSize * 0.55f;
    const auto clamped = std::min<std::size_t>(utf8ByteOffset, it->second.text.size());
    return Rect{static_cast<float>(clamped) * charW, 0.0f, 1.5f, it->second.fontSize * 1.25f};
}

void HeadlessTextEngine::ReleaseLayout(TextLayoutHandle handle) {
    m_layouts.erase(handle.id);
}

HeadlessFrameStats HeadlessSnapshotConsumer::Consume(const RenderSnapshot& snapshot) noexcept {
    HeadlessFrameStats stats{};
    stats.frameIndex = snapshot.FrameIndex();
    stats.commandCount = snapshot.CommandCount();
    snapshot.ForEach([&stats](const SnapshotCmd& cmd) {
        if (cmd.kind == SnapshotCmdKind::TextUtf8) {
            ++stats.textCommandCount;
            stats.totalUtf8Bytes += cmd.utf8Text.size();
        }
    });
    return stats;
}

} // namespace novaui3
