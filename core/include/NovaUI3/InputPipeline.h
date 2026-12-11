#pragma once

#include <cstdint>
#include "NovaUI3/Primitives.h"

namespace novaui3 {

// ============================================================================
// 1. GestureDragController (PRD §5.1: 4px threshold + Esc/Blur Cancel)
// ============================================================================
enum class DragPhase : std::uint8_t {
    Idle = 0,
    PointerDown,
    Dragging
};

enum class DragOutcome : std::uint8_t {
    None = 0,
    ClickTriggered,
    DragStarted,
    DragMoved,
    DropCommitted,
    DragCancelled
};

class GestureDragController {
public:
    static constexpr float kDefaultDragThresholdPx = 4.0f;

    explicit GestureDragController(float thresholdPx = kDefaultDragThresholdPx) noexcept
        : m_thresholdPx(thresholdPx) {}

    EventReply OnPointerDown(ElementHandle source, Vec2 pos) noexcept;
    DragOutcome OnPointerMove(Vec2 pos, EventReply& outReply) noexcept;
    DragOutcome OnPointerUp(Vec2 pos, bool validDropTarget, EventReply& outReply) noexcept;

    // Unconditionally cancels active drag (Esc / Alt+Tab / WM_KILLFOCUS / WM_CAPTURECHANGED)
    DragOutcome Cancel(EventReply& outReply) noexcept;

    [[nodiscard]] DragPhase Phase() const noexcept { return m_phase; }
    [[nodiscard]] ElementHandle SourceHandle() const noexcept { return m_source; }
    [[nodiscard]] Vec2 StartPos() const noexcept { return m_startPos; }
    [[nodiscard]] Vec2 CurrentPos() const noexcept { return m_currentPos; }

private:
    float m_thresholdPx{kDefaultDragThresholdPx};
    DragPhase m_phase{DragPhase::Idle};
    ElementHandle m_source{};
    Vec2 m_startPos{};
    Vec2 m_currentPos{};
};

// ============================================================================
// 2. HoverIntentTracker (160ms Hover Intent + 380ms Leave Debounce)
// ============================================================================
class HoverIntentTracker {
public:
    explicit HoverIntentTracker(float enterDelaySec = 0.160f, float leaveDebounceSec = 0.380f) noexcept
        : m_enterDelaySec(enterDelaySec), m_leaveDebounceSec(leaveDebounceSec) {}

    void SetDelays(float enterDelaySec, float leaveDebounceSec) noexcept {
        m_enterDelaySec = enterDelaySec;
        m_leaveDebounceSec = leaveDebounceSec;
    }

    void OnPointerEnter() noexcept;
    void OnPointerLeave() noexcept;

    // Returns true if expanded state changed on this tick
    bool Tick(float dt) noexcept;

    [[nodiscard]] bool IsExpanded() const noexcept { return m_expanded; }
    [[nodiscard]] bool HasPendingTimer() const noexcept {
        return (m_pointerInside && !m_expanded) || (!m_pointerInside && m_expanded);
    }

private:
    float m_enterDelaySec{0.160f};
    float m_leaveDebounceSec{0.380f};
    bool m_pointerInside{false};
    bool m_expanded{false};
    float m_timerSec{0.0f};
};

} // namespace novaui3
