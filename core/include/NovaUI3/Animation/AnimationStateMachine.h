#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "NovaUI3/Animation/Timeline.h"
#include "NovaUI3/Delegate.h"

namespace novaui3::anim {

struct AnimTransition {
    std::string fromState; // "*" matches any state
    std::string toState;
    std::string triggerName;
    std::function<bool()> condition;
    float blendDurationSec{0.15f};
};

// ============================================================================
// AnimationStateMachine: Declarative UI/Game Animation FSM with Cross-Fade
// ============================================================================
class AnimationStateMachine {
public:
    void AddState(std::string name, std::shared_ptr<Timeline> timeline = nullptr);
    void SetInitialState(std::string_view name);
    void AddTransition(AnimTransition transition);

    void SetTrigger(std::string_view triggerName);
    void SetBool(std::string_view key, bool val) { m_bools[std::string(key)] = val; }
    void SetFloat(std::string_view key, float val) { m_floats[std::string(key)] = val; }
    [[nodiscard]] bool GetBool(std::string_view key, bool def = false) const noexcept;
    [[nodiscard]] float GetFloat(std::string_view key, float def = 0.0f) const noexcept;

    bool Tick(float dt);

    [[nodiscard]] const std::string& CurrentState() const noexcept { return m_currentState; }
    [[nodiscard]] const std::string& PreviousState() const noexcept { return m_previousState; }
    [[nodiscard]] float BlendWeight() const noexcept { return m_blendWeight; }
    [[nodiscard]] bool IsBlending() const noexcept { return m_blendWeight < 1.0f; }

    Delegate<const std::string&>& OnStateEntered() noexcept { return m_onStateEntered; }
    Delegate<const std::string&>& OnStateExited() noexcept { return m_onStateExited; }

private:
    void EnterState(const std::string& nextState, float blendDurationSec);

    std::unordered_map<std::string, std::shared_ptr<Timeline>> m_states;
    std::vector<AnimTransition> m_transitions;
    std::unordered_set<std::string> m_triggers;
    std::unordered_map<std::string, bool> m_bools;
    std::unordered_map<std::string, float> m_floats;

    std::string m_currentState;
    std::string m_previousState;
    float m_blendElapsed{0.0f};
    float m_blendDuration{0.0f};
    float m_blendWeight{1.0f};

    Delegate<const std::string&> m_onStateEntered;
    Delegate<const std::string&> m_onStateExited;
};

} // namespace novaui3::anim
