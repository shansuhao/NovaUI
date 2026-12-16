#include "NovaUI3/Animation/AnimationDirector.h"
#include <algorithm>

namespace novaui3::anim {

void AnimationDirector::AddTimeline(std::shared_ptr<Timeline> timeline) {
    if (timeline) m_timelines.push_back(std::move(timeline));
}

void AnimationDirector::AddStateMachine(std::shared_ptr<AnimationStateMachine> fsm) {
    if (fsm) m_fsms.push_back(std::move(fsm));
}

bool AnimationDirector::HasActiveAnimations() const noexcept {
    if (m_propertyEngine.ActiveTrackCount() > 0) return true;
    for (const auto& tl : m_timelines) {
        if (tl && tl->IsPlaying()) return true;
    }
    for (const auto& fsm : m_fsms) {
        if (fsm && fsm->IsBlending()) return true;
    }
    return false;
}

bool AnimationDirector::Tick(float rawDt) {
    if (m_paused) return false;
    const float clampedDt = std::clamp(rawDt, 0.0f, AnimationClock::kMaxDtSec) * m_timeScale;
    bool anyActive = m_propertyEngine.Tick(clampedDt).hasActiveTracks;

    for (const auto& tl : m_timelines) {
        if (tl && tl->Tick(clampedDt)) anyActive = true;
    }
    for (const auto& fsm : m_fsms) {
        if (fsm && fsm->Tick(clampedDt)) anyActive = true;
    }
    return anyActive;
}

} // namespace novaui3::anim
