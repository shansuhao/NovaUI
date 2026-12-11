#include "NovaUI3/InputPipeline.h"
#include <cmath>

namespace novaui3 {

// ============================================================================
// GestureDragController
// ============================================================================
EventReply GestureDragController::OnPointerDown(ElementHandle source, Vec2 pos) noexcept {
    m_source     = source;
    m_startPos   = pos;
    m_currentPos = pos;
    m_phase      = DragPhase::PointerDown;
    return EventReply::Handled(false, false);
}

DragOutcome GestureDragController::OnPointerMove(Vec2 pos, EventReply& outReply) noexcept {
    m_currentPos = pos;
    if (m_phase == DragPhase::Idle) {
        outReply = EventReply::Unhandled();
        return DragOutcome::None;
    }

    if (m_phase == DragPhase::PointerDown) {
        const float dx = pos.x - m_startPos.x;
        const float dy = pos.y - m_startPos.y;
        const float dist = std::hypot(dx, dy);
        if (dist >= m_thresholdPx) {
            m_phase  = DragPhase::Dragging;
            outReply = EventReply::Handled(true, true); // Capture pointer!
            return DragOutcome::DragStarted;
        }
        outReply = EventReply::Handled(false, false);
        return DragOutcome::None;
    }

    // Already Dragging
    outReply = EventReply::Handled(true, true);
    return DragOutcome::DragMoved;
}

DragOutcome GestureDragController::OnPointerUp(Vec2 pos, bool validDropTarget, EventReply& outReply) noexcept {
    m_currentPos = pos;
    if (m_phase == DragPhase::Idle) {
        outReply = EventReply::Unhandled();
        return DragOutcome::None;
    }

    const DragPhase prev = m_phase;
    m_phase  = DragPhase::Idle;
    m_source = ElementHandle{};

    if (prev == DragPhase::PointerDown) {
        outReply = EventReply::Handled(true, false);
        return DragOutcome::ClickTriggered;
    }

    outReply = EventReply::Handled(true, false); // Release pointer capture
    return validDropTarget ? DragOutcome::DropCommitted : DragOutcome::DragCancelled;
}

DragOutcome GestureDragController::Cancel(EventReply& outReply) noexcept {
    if (m_phase == DragPhase::Idle) {
        outReply = EventReply::Unhandled();
        return DragOutcome::None;
    }
    const bool wasDragging = (m_phase == DragPhase::Dragging);
    m_phase  = DragPhase::Idle;
    m_source = ElementHandle{};
    outReply = EventReply::Handled(wasDragging, false);
    return DragOutcome::DragCancelled;
}

// ============================================================================
// HoverIntentTracker
// ============================================================================
void HoverIntentTracker::OnPointerEnter() noexcept {
    m_pointerInside = true;
    m_timerSec = 0.0f;
}

void HoverIntentTracker::OnPointerLeave() noexcept {
    m_pointerInside = false;
    m_timerSec = 0.0f;
}

bool HoverIntentTracker::Tick(float dt) noexcept {
    if (dt < 0.0f) return false;

    if (m_pointerInside && !m_expanded) {
        m_timerSec += dt;
        if (m_timerSec >= m_enterDelaySec) {
            m_expanded = true;
            m_timerSec = 0.0f;
            return true;
        }
    } else if (!m_pointerInside && m_expanded) {
        m_timerSec += dt;
        if (m_timerSec >= m_leaveDebounceSec) {
            m_expanded = false;
            m_timerSec = 0.0f;
            return true;
        }
    }
    return false;
}

} // namespace novaui3
