#pragma once

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>
#include "NovaUI3/Types.h"

namespace novaui3 {

// Forward declaration to keep L3.0 / L2 interfaces strictly acyclic
class UIElement;

// ============================================================================
// 1. Generational Weak Handle (Zero UAF across animations, callbacks & queues)
// ============================================================================
struct ElementHandle {
    std::uint32_t index{0};
    std::uint32_t generation{0};

    [[nodiscard]] constexpr bool Valid() const noexcept { return generation != 0; }
    [[nodiscard]] constexpr bool operator==(const ElementHandle&) const noexcept = default;
};

class ElementHandleRegistry {
public:
    ElementHandleRegistry() {
        // Reserve slot 0 as invalid sentinel
        m_slots.push_back(Slot{});
    }

    [[nodiscard]] ElementHandle Register(UIElement* elem) {
        if (!m_freeList.empty()) {
            const std::uint32_t idx = m_freeList.back();
            m_freeList.pop_back();
            auto& slot = m_slots[idx];
            slot.ptr = elem;
            if (slot.generation == 0) slot.generation = 1;
            return ElementHandle{idx, slot.generation};
        }
        const auto idx = static_cast<std::uint32_t>(m_slots.size());
        m_slots.push_back(Slot{elem, 1});
        return ElementHandle{idx, 1};
    }

    void Unregister(ElementHandle handle) noexcept {
        if (!handle.Valid() || handle.index >= m_slots.size()) return;
        auto& slot = m_slots[handle.index];
        if (slot.generation != handle.generation) return;
        slot.ptr = nullptr;
        ++slot.generation;
        if (slot.generation == 0) slot.generation = 1;
        m_freeList.push_back(handle.index);
    }

    [[nodiscard]] bool IsAlive(ElementHandle handle) const noexcept {
        if (!handle.Valid() || handle.index >= m_slots.size()) return false;
        const auto& slot = m_slots[handle.index];
        return slot.generation == handle.generation && slot.ptr != nullptr;
    }

    [[nodiscard]] UIElement* Resolve(ElementHandle handle) const noexcept {
        if (!IsAlive(handle)) return nullptr;
        return m_slots[handle.index].ptr;
    }

    [[nodiscard]] std::size_t ActiveCount() const noexcept {
        return m_slots.size() - 1 - m_freeList.size();
    }

private:
    struct Slot {
        UIElement* ptr{nullptr};
        std::uint32_t generation{0};
    };
    std::vector<Slot> m_slots;
    std::vector<std::uint32_t> m_freeList;
};

// ============================================================================
// 2. Three-Tier DirtyFlags (Layout / Paint / Volatile)
// ============================================================================
enum class DirtyFlags : std::uint8_t {
    None     = 0,
    Layout   = 1u << 0, // Triggers Yoga relayout
    Paint    = 1u << 1, // Paint-only invalidation (0 Yoga relayouts)
    Volatile = 1u << 2  // High-frequency per-frame dynamic property
};

[[nodiscard]] constexpr DirtyFlags operator|(DirtyFlags a, DirtyFlags b) noexcept {
    return static_cast<DirtyFlags>(static_cast<std::uint8_t>(a) | static_cast<std::uint8_t>(b));
}
[[nodiscard]] constexpr DirtyFlags operator&(DirtyFlags a, DirtyFlags b) noexcept {
    return static_cast<DirtyFlags>(static_cast<std::uint8_t>(a) & static_cast<std::uint8_t>(b));
}
inline DirtyFlags& operator|=(DirtyFlags& a, DirtyFlags b) noexcept {
    a = a | b;
    return a;
}
[[nodiscard]] constexpr bool HasDirty(DirtyFlags mask, DirtyFlags flag) noexcept {
    return (static_cast<std::uint8_t>(mask) & static_cast<std::uint8_t>(flag)) != 0;
}

// ============================================================================
// 3. Dual-Mode ExecutionModel, ViewportMetrics & EventReply (Glossary v2.0)
// ============================================================================
enum class ExecutionMode : std::uint8_t {
    DesktopSingleThread = 0, // Event-driven, 0fps idle sleep
    GameSingleThread,        // Main-thread synchronous command submission
    GameMultiThread          // UI thread produces RenderSnapshot -> GPU thread consumes (N-frames ring)
};

struct ViewportMetrics {
    float logicalWidth{1280.0f};
    float logicalHeight{720.0f};
    float dpiScale{1.0f};        // Desktop Per-Monitor DPI (1.0 / 1.25 / 1.5 / 2.0)
    float uiScale{1.0f};         // Game reference resolution scale
    Edges safeAreaInsets{};      // Console / notch safe area

    [[nodiscard]] constexpr std::uint32_t PhysicalWidth() const noexcept {
        return static_cast<std::uint32_t>(logicalWidth * dpiScale);
    }
    [[nodiscard]] constexpr std::uint32_t PhysicalHeight() const noexcept {
        return static_cast<std::uint32_t>(logicalHeight * dpiScale);
    }
};

struct EventReply {
    bool consumed{false};        // true = UI consumes input (prevents game click-through)
    bool needsRedraw{false};     // true = visual state changed
    bool capturePointer{false};  // requests pointer capture during drag/slide

    [[nodiscard]] static constexpr EventReply Unhandled() noexcept { return {}; }
    [[nodiscard]] static constexpr EventReply Handled(bool redraw = true, bool capture = false) noexcept {
        return EventReply{true, redraw, capture};
    }
};

// ============================================================================
// 4. Opaque Cross-Backend Handles & L2 Minimal Contracts
// ============================================================================
struct TextLayoutHandle {
    std::uint64_t id{0};
    [[nodiscard]] constexpr bool Valid() const noexcept { return id != 0; }
    [[nodiscard]] constexpr bool operator==(const TextLayoutHandle&) const noexcept = default;
};

struct TextureHandle {
    std::uint64_t id{0};
    [[nodiscard]] constexpr bool Valid() const noexcept { return id != 0; }
    [[nodiscard]] constexpr bool operator==(const TextureHandle&) const noexcept = default;
};

struct TextStyleDesc {
    std::string_view fontFamily{"Segoe UI Variable"};
    float fontSize{13.0f};
    FontWeight weight{FontWeight::Regular};
    TextAlign align{TextAlign::Left};
    bool singleLine{true};
    bool ellipsis{true};
};

class ITextEngine {
public:
    virtual ~ITextEngine() = default;
    [[nodiscard]] virtual Vec2 MeasureTextUtf8(std::string_view utf8, const TextStyleDesc& style, float maxWidth) = 0;
    [[nodiscard]] virtual TextLayoutHandle CreateOrCacheLayout(
        std::string_view utf8, const TextStyleDesc& style, float maxWidth, float maxHeight) = 0;
    [[nodiscard]] virtual std::uint32_t HitTestPoint(TextLayoutHandle handle, float localX, float localY) = 0;
    [[nodiscard]] virtual Rect GetCaretRect(TextLayoutHandle handle, std::uint32_t utf8ByteOffset) = 0;
};

class IPopupPresenter {
public:
    virtual ~IPopupPresenter() = default;
    virtual std::uint32_t ShowPopup(std::shared_ptr<UIElement> content, Rect anchorLogical, bool modal) = 0;
    virtual void DismissPopup(std::uint32_t popupId) = 0;
};

} // namespace novaui3
