#include "NovaUI3/FrameArena.h"
#include <algorithm>
#include <cstring>

namespace novaui3 {

namespace {
[[nodiscard]] std::size_t AlignUp(std::size_t value, std::size_t alignment) noexcept {
    const std::size_t mask = alignment - 1u;
    return (value + mask) & ~mask;
}
} // namespace

ChunkedArena::ChunkedArena(std::size_t chunkBytes)
    : m_chunkBytes(std::max<std::size_t>(chunkBytes, 4096u)) {
    AllocateNewChunk(m_chunkBytes);
}

void ChunkedArena::AllocateNewChunk(std::size_t minBytes) {
    const std::size_t cap = std::max(m_chunkBytes, minBytes);
    Chunk c;
    c.data = std::make_unique<std::byte[]>(cap);
    c.capacity = cap;
    c.offset = 0;
    m_chunks.push_back(std::move(c));
    m_activeChunk = m_chunks.size() - 1;
}

void* ChunkedArena::Allocate(std::size_t bytes, std::size_t alignment) {
    if (bytes == 0) bytes = 1;
    if (alignment == 0) alignment = 1;

    while (m_activeChunk < m_chunks.size()) {
        auto& chunk = m_chunks[m_activeChunk];
        const std::size_t aligned = AlignUp(chunk.offset, alignment);
        if (aligned + bytes <= chunk.capacity) {
            void* ptr = chunk.data.get() + aligned;
            const std::size_t delta = (aligned + bytes) - chunk.offset;
            chunk.offset = aligned + bytes;
            m_usedBytes += delta;
            if (m_usedBytes > m_peakBytes) m_peakBytes = m_usedBytes;
            return ptr;
        }
        ++m_activeChunk;
    }

    AllocateNewChunk(bytes + alignment);
    auto& chunk = m_chunks[m_activeChunk];
    const std::size_t aligned = AlignUp(chunk.offset, alignment);
    void* ptr = chunk.data.get() + aligned;
    chunk.offset = aligned + bytes;
    m_usedBytes += chunk.offset;
    if (m_usedBytes > m_peakBytes) m_peakBytes = m_usedBytes;
    return ptr;
}

std::string_view ChunkedArena::CopyString(std::string_view src) {
    if (src.empty()) return {};
    auto* dst = static_cast<char*>(Allocate(src.size(), alignof(char)));
    std::memcpy(dst, src.data(), src.size());
    return std::string_view(dst, src.size());
}

void ChunkedArena::Reset() noexcept {
    for (auto& chunk : m_chunks) {
        chunk.offset = 0;
    }
    m_activeChunk = 0;
    m_usedBytes = 0;
}

std::size_t DeferredReleaseQueue::FlushCompleted(std::uint64_t completedGpuFenceFrame) {
    std::size_t destroyed = 0;

    auto textIt = m_textQueue.begin();
    while (textIt != m_textQueue.end()) {
        if (textIt->frameIndex <= completedGpuFenceFrame) {
            if (m_destroyText) m_destroyText(textIt->handle);
            textIt = m_textQueue.erase(textIt);
            ++destroyed;
        } else {
            ++textIt;
        }
    }

    auto texIt = m_texQueue.begin();
    while (texIt != m_texQueue.end()) {
        if (texIt->frameIndex <= completedGpuFenceFrame) {
            if (m_destroyTex) m_destroyTex(texIt->handle);
            texIt = m_texQueue.erase(texIt);
            ++destroyed;
        } else {
            ++texIt;
        }
    }

    return destroyed;
}

FrameRingBuffer::FrameRingBuffer(std::size_t maxFramesInFlight, std::size_t chunkBytes) {
    const std::size_t count = std::max<std::size_t>(maxFramesInFlight, 1u);
    m_slots.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        m_slots.emplace_back(chunkBytes);
    }
}

RenderSnapshot& FrameRingBuffer::BeginFrame(std::uint64_t frameIndex, const ViewportMetrics& metrics) {
    auto& slot = m_slots[static_cast<std::size_t>(frameIndex % m_slots.size())];
    slot.arena.Reset();
    slot.snapshot.Begin(&slot.arena, frameIndex, metrics);
    return slot.snapshot;
}

std::size_t FrameRingBuffer::NotifyGpuFenceCompleted(std::uint64_t completedFenceFrame) {
    return m_releaseQueue.FlushCompleted(completedFenceFrame);
}

} // namespace novaui3
