#pragma once

#include <string>
#include "NovaUI3/StyleSheet.h"

namespace novaui3 {

struct AnimatedFloat {
    float current{0.0f};
    float target{0.0f};
    float velocity{0.0f};
    float start{0.0f};
    float elapsed{0.0f};
    float duration{0.14f};
    TransitionCurve curve{TransitionCurve::EaseOutCubic};
    float stiffness{380.0f};
    float damping{26.0f};
    bool active{false};
    bool initialized{false};

    void Snap(float v) noexcept {
        current = target = start = v;
        velocity = 0.0f;
        elapsed = duration;
        active = false;
        initialized = true;
    }

    void AnimateTo(float nextTarget, const TransitionSpec* spec) noexcept;
    bool Update(float dt) noexcept;
};

struct AnimatedColor {
    Color current{0, 0, 0, 0};
    Color start{0, 0, 0, 0};
    Color target{0, 0, 0, 0};
    float elapsed{0.0f};
    float duration{0.14f};
    bool active{false};
    bool initialized{false};

    void Snap(Color c) noexcept {
        current = start = target = c;
        elapsed = duration;
        active = false;
        initialized = true;
    }

    void AnimateTo(Color nextTarget, const TransitionSpec* spec) noexcept;
    bool Update(float dt) noexcept;
};

class ElementAnimator {
public:
    void SyncTargets(const ComputedStyle& targetStyle, bool immediate = false);
    void PlayKeyframe(const KeyframeAnimation& anim);
    bool Update(float dt);
    void ApplyTo(ComputedStyle& style) const noexcept;
    [[nodiscard]] bool IsActive() const noexcept;

private:
    friend struct AnimatorTrackTable;

    AnimatedColor m_bg;
    AnimatedColor m_color;
    AnimatedColor m_borderColor;
    AnimatedFloat m_opacity;
    AnimatedFloat m_scale;
    AnimatedFloat m_translateX;
    AnimatedFloat m_translateY;

    // Active one-shot keyframe overlay
    bool m_kfActive{false};
    KeyframeAnimation m_kfAnim{};
    float m_kfElapsed{0.0f};
    float m_kfOpacityMul{1.0f};
    float m_kfScaleMul{1.0f};
    float m_kfDx{0.0f};
    float m_kfDy{0.0f};
};

} // namespace novaui3
