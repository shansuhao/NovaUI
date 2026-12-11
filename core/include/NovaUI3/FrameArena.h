#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>
#include <vector>
#include "NovaUI3/Primitives.h"

namespace novaui3 {

// ============================================================================
// 1. ChunkedArena: 256KB Linked-Chunk Linear Allocator (Zero steady-state malloc)
// ============================================================================
class ChunkedArena {
public:
    static constexpr std::size_t kDefaultChunkBytes = 256u * 1024u;

    explicit ChunkedArena(std::size_t chunkBytes = kDefaultChunkBytes);
    ~ChunkedArena() = default;

    ChunkedArena(const ChunkedArena&) = delete;
    ChunkedArena& operator=(const ChunkedArena&) = delete;
    ChunkedArena(ChunkedArena&&) noexcept = default;
    ChunkedArena& operator=(ChunkedArena&&) noexcept = default;

    // Allocates aligned raw memory inside the current chunk (or links a new chunk without moving old pointers)
    [[nodiscard]] void* Allocate(std::size_t bytes, std::size_t alignment = alignof(std::max_align_t));

    template <typename T, typename... Args>
    [[nodiscard]] T* Emplace(Args&&... args) {
        void* mem = Allocate(sizeof(T), alignof(T));
        return new (mem) T(std::forward<Args>(args)...);
    }

    // Copies UTF-8 text into Arena memory and returns a self-contained string_view (zero UAF)
    [[nodiscard]] std::string_view CopyString(std::string_view src);

    // Resets allocation cursors while keeping allocated chunks warm for 0-malloc steady-state frames
    void Reset() noexcept;

    [[nodiscard]] std::size_t UsedBytes() const noexcept { return m_usedBytes; }
    [[nodiscard]] std::size_t PeakBytes() const noexcept { return m_peakBytes; }
    [[nodiscard]] std::size_t ChunkCount() const noexcept { return m_chunks.size(); }

private:
    struct Chunk {
        std::unique_ptr<std::byte[]> data;
        std::size_t capacity{0};
        std::size_t offset{0};
    };

    void AllocateNewChunk(std::size_t minBytes);

    std::size_t m_chunkBytes{kDefaultChunkBytes};
    std::vector<Chunk> m_chunks;
    std::size_t m_activeChunk{0};
    std::size_t m_usedBytes{0};
    std::size_t m_peakBytes{0};
};

// ============================================================================
// 2. Self-Contained Immutable RenderSnapshot (POD commands + Arena UTF-8 slices)
// ============================================================================
enum class SnapshotCmdKind : std::uint8_t {
    RoundedRect = 0,
    TextUtf8,
    Shadow,
    PushClip,
    PopClip,
    PushTransform,
    PopTransform
};

struct SnapshotCmd {
    SnapshotCmdKind kind{SnapshotCmdKind::RoundedRect};
    Rect rect{};
    float radius{0.0f};
    float borderWidth{0.0f};
    Color fill{};
    Color borderColor{};
    Color textColor{};
    std::string_view utf8Text{}; // Strictly points inside the owning ChunkedArena
    TextLayoutHandle layoutHandle{};
    float fontSize{13.0f};
    Vec2 translate{};
    float scale{1.0f};
    float opacity{1.0f};
};

class RenderSnapshot {
public:
    void Begin(ChunkedArena* arena, std::uint64_t frameIndex, const ViewportMetrics& metrics) noexcept {
        m_arena = arena;
        m_frameIndex = frameIndex;
        m_metrics = metrics;
        m_head = nullptr;
        m_tail = nullptr;
        m_count = 0;
    }

    // Appends a command into Arena memory (0 heap allocations in steady state)
    void Push(const SnapshotCmd& cmd) {
        if (!m_arena) return;
        auto* node = m_arena->Emplace<CmdNode>();
        node->cmd = cmd;
        if (!cmd.utf8Text.empty()) {
            node->cmd.utf8Text = m_arena->CopyString(cmd.utf8Text);
        }
        node->next = nullptr;
        if (!m_head) {
            m_head = node;
            m_tail = node;
        } else {
            m_tail->next = node;
            m_tail = node;
        }
        ++m_count;
    }

    template <typename Fn>
    void ForEach(Fn&& fn) const {
        for (const CmdNode* cur = m_head; cur != nullptr; cur = cur->next) {
            fn(cur->cmd);
        }
    }

    [[nodiscard]] std::uint64_t FrameIndex() const noexcept { return m_frameIndex; }
    [[nodiscard]] const ViewportMetrics& Metrics() const noexcept { return m_metrics; }
    [[nodiscard]] std::size_t CommandCount() const noexcept { return m_count; }
    [[nodiscard]] bool Empty() const noexcept { return m_count == 0; }

private:
    struct CmdNode {
        SnapshotCmd cmd{};
        CmdNode* next{nullptr};
    };

    ChunkedArena* m_arena{nullptr};
    std::uint64_t m_frameIndex{0};
    ViewportMetrics m_metrics{};
    CmdNode* m_head{nullptr};
    CmdNode* m_tail{nullptr};
    std::size_t m_count{0};
};

// ============================================================================
// 3. DeferredReleaseQueue & N-Frames-In-Flight Ring (GameMultiThread GPU Safety)
// ============================================================================
class DeferredReleaseQueue {
public:
    using DestroyTextLayoutFn = std::function<void(TextLayoutHandle)>;
    using DestroyTextureFn    = std::function<void(TextureHandle)>;

    void SetDestroyCallbacks(DestroyTextLayoutFn textFn, DestroyTextureFn texFn) {
        m_destroyText = std::move(textFn);
        m_destroyTex = std::move(texFn);
    }

    void EnqueueTextLayout(std::uint64_t frameIndex, TextLayoutHandle handle) {
        if (handle.Valid()) m_textQueue.push_back({frameIndex, handle});
    }

    void EnqueueTexture(std::uint64_t frameIndex, TextureHandle handle) {
        if (handle.Valid()) m_texQueue.push_back({frameIndex, handle});
    }

    // Destroys all resources whose frameIndex <= completedGpuFenceFrame
    std::size_t FlushCompleted(std::uint64_t completedGpuFenceFrame);

    [[nodiscard]] std::size_t PendingCount() const noexcept {
        return m_textQueue.size() + m_texQueue.size();
    }

private:
    struct PendingText { std::uint64_t frameIndex; TextLayoutHandle handle; };
    struct PendingTex  { std::uint64_t frameIndex; TextureHandle handle; };

    std::vector<PendingText> m_textQueue;
    std::vector<PendingTex> m_texQueue;
    DestroyTextLayoutFn m_destroyText;
    DestroyTextureFn m_destroyTex;
};

class FrameRingBuffer {
public:
    explicit FrameRingBuffer(std::size_t maxFramesInFlight = 3,
                             std::size_t chunkBytes = ChunkedArena::kDefaultChunkBytes);

    // Acquires the slot for frameIndex % N, resets its Arena, and begins a fresh RenderSnapshot
    RenderSnapshot& BeginFrame(std::uint64_t frameIndex, const ViewportMetrics& metrics);

    // Notifies that GPU has finished all work up to completedFenceFrame -> flushes DeferredReleaseQueue
    std::size_t NotifyGpuFenceCompleted(std::uint64_t completedFenceFrame);

    [[nodiscard]] DeferredReleaseQueue& ReleaseQueue() noexcept { return m_releaseQueue; }
    [[nodiscard]] std::size_t SlotCount() const noexcept { return m_slots.size(); }
    [[nodiscard]] const ChunkedArena& ArenaAt(std::size_t slot) const noexcept { return m_slots[slot].arena; }

private:
    struct FrameSlot {
        ChunkedArena arena;
        RenderSnapshot snapshot;
        explicit FrameSlot(std::size_t chunkBytes) : arena(chunkBytes) {}
    };

    std::vector<FrameSlot> m_slots;
    DeferredReleaseQueue m_releaseQueue;
};

} // namespace novaui3
