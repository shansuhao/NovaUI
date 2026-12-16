#include "NovaUI3/Animation/AnimationStateMachine.h"
#include <algorithm>

namespace novaui3::anim {

void AnimationStateMachine::AddState(std::string name, std::shared_ptr<Timeline> timeline) {
    const bool first = m_states.empty();
    m_states[name] = std::move(timeline);
    if (first && m_currentState.empty()) {
        m_currentState = std::move(name);
    }
}

void AnimationStateMachine::SetInitialState(std::string_view name) {
    const std::string key(name);
    if (m_states.count(key) == 0) return;
    m_currentState = key;
    m_previousState.clear();
    m_blendWeight = 1.0f;
    if (auto& tl = m_states[m_currentState]) tl->Play();
}

void AnimationStateMachine::AddTransition(AnimTransition transition) {
    m_transitions.push_back(std::move(transition));
}

void AnimationStateMachine::SetTrigger(std::string_view triggerName) {
    m_triggers.insert(std::string(triggerName));
}

bool AnimationStateMachine::GetBool(std::string_view key, bool def) const noexcept {
    if (auto it = m_bools.find(std::string(key)); it != m_bools.end()) return it->second;
    return def;
}

float AnimationStateMachine::GetFloat(std::string_view key, float def) const noexcept {
    if (auto it = m_floats.find(std::string(key)); it != m_floats.end()) return it->second;
    return def;
}

void AnimationStateMachine::EnterState(const std::string& nextState, float blendDurationSec) {
    if (nextState == m_currentState || m_states.count(nextState) == 0) return;
    if (!m_currentState.empty()) {
        m_onStateExited.Broadcast(m_currentState);
    }
    m_previousState = m_currentState;
    m_currentState = nextState;
    m_blendDuration = std::max(0.0f, blendDurationSec);
    m_blendElapsed = 0.0f;
    m_blendWeight = (m_blendDuration > 1e-5f) ? 0.0f : 1.0f;

    if (auto& tl = m_states[m_currentState]) {
        tl->Stop();
        tl->Play();
    }
    m_onStateEntered.Broadcast(m_currentState);
}

bool AnimationStateMachine::Tick(float dt) {
    bool active = false;

    for (const auto& tr : m_transitions) {
        if (tr.fromState != "*" && tr.fromState != m_currentState) continue;
        const bool trigOk = tr.triggerName.empty() || m_triggers.count(tr.triggerName) > 0;
        const bool condOk = !tr.condition || tr.condition();
        if (trigOk && condOk) {
            if (!tr.triggerName.empty()) m_triggers.erase(tr.triggerName);
            EnterState(tr.toState, tr.blendDurationSec);
            active = true;
            break;
        }
    }
    m_triggers.clear();

    if (m_blendWeight < 1.0f && m_blendDuration > 1e-5f) {
        m_blendElapsed += std::max(0.0f, dt);
        m_blendWeight = std::clamp(m_blendElapsed / m_blendDuration, 0.0f, 1.0f);
        active = true;
    }

    if (auto it = m_states.find(m_currentState); it != m_states.end() && it->second) {
        if (it->second->Tick(dt)) active = true;
    }
    if (m_blendWeight < 1.0f && !m_previousState.empty()) {
        if (auto it = m_states.find(m_previousState); it != m_states.end() && it->second) {
            (void)it->second->Tick(dt);
        }
    }
    return active;
}

} // namespace novaui3::anim
