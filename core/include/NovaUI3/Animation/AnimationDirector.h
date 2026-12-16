#pragma once

#include <memory>
#include <vector>
#include "NovaUI3/Animation/AnimationStateMachine.h"
#include "NovaUI3/Animation/Timeline.h"
#include "NovaUI3/AnimationEngine.h"

namespace novaui3::anim {

// ============================================================================
// AnimationDirector: Unified Orchestrator for Timelines, FSMs & Property Tracks
// Supports global pause, time-scale, reduced-motion, and 0fps idle detection.
// ============================================================================
class AnimationDirector final {
public:
    explicit AnimationDirector(ElementHandleRegistry* registry = nullptr)
        : m_propertyEngine(registry) {}

    void AddTimeline(std::shared_ptr<Timeline> timeline);
    void AddStateMachine(std::shared_ptr<AnimationStateMachine> fsm);

    void SetPaused(bool paused) noexcept { m_paused = paused; }
    void SetTimeScale(float scale) noexcept { m_timeScale = (scale > 0.0f ? scale : 0.0f); }
    void SetReducedMotion(bool reduced) noexcept { m_propertyEngine.Clock().reducedMotion = reduced; }

    [[nodiscard]] bool IsPaused() const noexcept { return m_paused; }
    [[nodiscard]] bool HasActiveAnimations() const noexcept;
    [[nodiscard]] AnimationEngine& PropertyEngine() noexcept { return m_propertyEngine; }

    bool Tick(float rawDt);

private:
    AnimationEngine m_propertyEngine;
    std::vector<std::shared_ptr<Timeline>> m_timelines;
    std::vector<std::shared_ptr<AnimationStateMachine>> m_fsms;
    bool m_paused{false};
    float m_timeScale{1.0f};
};

} // namespace novaui3::anim
