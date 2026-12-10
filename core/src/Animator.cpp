#include "NovaUI3/Animator.h"
#include <algorithm>
#include <cmath>

namespace novaui3 {

namespace {

const TransitionSpec* FindTransition(const std::vector<TransitionSpec>& list, std::string_view prop) {
    const TransitionSpec* allSpec = nullptr;
    for (const auto& t : list) {
        if (t.property == prop) return &t;
        if (t.property == "all") allSpec = &t;
    }
    return allSpec;
}

float EaseOutCubic(float t) noexcept {
    const float u = 1.0f - std::clamp(t, 0.0f, 1.0f);
    return 1.0f - u * u * u;
}

} // namespace

void AnimatedFloat::AnimateTo(float nextTarget, const TransitionSpec* spec) noexcept {
    if (!initialized || !spec || spec->durationSec <= 0.001f) {
        Snap(nextTarget);
        return;
    }
    if (std::fabs(target - nextTarget) < 1e-4f) {
        return;
    }
    start = current;
    target = nextTarget;
    elapsed = 0.0f;
    duration = spec->durationSec;
    curve = spec->curve;
    stiffness = spec->springStiffness;
    damping = spec->springDamping;
    active = true;
}

bool AnimatedFloat::Update(float dt) noexcept {
    if (!active) return false;
    dt = std::clamp(dt, 0.0f, 0.05f);

    if (curve == TransitionCurve::Spring) {
        // Semi-implicit Euler damped harmonic oscillator (sub-stepped for 100% stability)
        constexpr int kSubSteps = 4;
        const float h = dt / static_cast<float>(kSubSteps);
        for (int s = 0; s < kSubSteps; ++s) {
            const float force = -stiffness * (current - target) - damping * velocity;
            velocity += force * h;
            current += velocity * h;
        }
        if (std::fabs(current - target) < 0.001f && std::fabs(velocity) < 0.005f) {
            current = target;
            velocity = 0.0f;
            active = false;
        }
        return true;
    }

    elapsed += dt;
    const float t = std::clamp(elapsed / std::max(0.001f, duration), 0.0f, 1.0f);
    const float k = (curve == TransitionCurve::Linear) ? t : EaseOutCubic(t);
    current = start + (target - start) * k;
    if (t >= 1.0f) {
        current = target;
        active = false;
    }
    return true;
}

void AnimatedColor::AnimateTo(Color nextTarget, const TransitionSpec* spec) noexcept {
    if (!initialized || !spec || spec->durationSec <= 0.001f) {
        Snap(nextTarget);
        return;
    }
    if (target == nextTarget) return;
    start = current;
    target = nextTarget;
    elapsed = 0.0f;
    duration = spec->durationSec;
    active = true;
}

bool AnimatedColor::Update(float dt) noexcept {
    if (!active) return false;
    dt = std::clamp(dt, 0.0f, 0.05f);
    elapsed += dt;
    const float t = std::clamp(elapsed / std::max(0.001f, duration), 0.0f, 1.0f);
    current = Color::Lerp(start, target, EaseOutCubic(t));
    if (t >= 1.0f) {
        current = target;
        active = false;
    }
    return true;
}

void ElementAnimator::SyncTargets(const ComputedStyle& targetStyle, bool immediate) {
    if (immediate) {
        m_bg.Snap(targetStyle.background);
        m_color.Snap(targetStyle.color);
        m_borderColor.Snap(targetStyle.borderColor);
        m_opacity.Snap(targetStyle.opacity);
        m_scale.Snap(targetStyle.scale);
        m_translateX.Snap(targetStyle.translateX);
        m_translateY.Snap(targetStyle.translateY);
        return;
    }
    m_bg.AnimateTo(targetStyle.background, FindTransition(targetStyle.transitions, "background"));
    m_color.AnimateTo(targetStyle.color, FindTransition(targetStyle.transitions, "color"));
    m_borderColor.AnimateTo(targetStyle.borderColor, FindTransition(targetStyle.transitions, "border-color"));
    m_opacity.AnimateTo(targetStyle.opacity, FindTransition(targetStyle.transitions, "opacity"));
    m_scale.AnimateTo(targetStyle.scale, FindTransition(targetStyle.transitions, "scale"));
    m_translateX.AnimateTo(targetStyle.translateX, FindTransition(targetStyle.transitions, "translate-x"));
    m_translateY.AnimateTo(targetStyle.translateY, FindTransition(targetStyle.transitions, "translate-y"));
}

void ElementAnimator::PlayKeyframe(const KeyframeAnimation& anim) {
    if (anim.steps.empty()) return;
    m_kfAnim = anim;
    m_kfElapsed = 0.0f;
    m_kfActive = true;
}

bool ElementAnimator::Update(float dt) {
    bool changed = false;
    changed |= m_bg.Update(dt);
    changed |= m_color.Update(dt);
    changed |= m_borderColor.Update(dt);
    changed |= m_opacity.Update(dt);
    changed |= m_scale.Update(dt);
    changed |= m_translateX.Update(dt);
    changed |= m_translateY.Update(dt);

    if (m_kfActive) {
        changed = true;
        m_kfElapsed += std::clamp(dt, 0.0f, 0.05f);
        const float p = std::clamp(m_kfElapsed / std::max(0.01f, m_kfAnim.durationSec), 0.0f, 1.0f);

        // Find bounding keyframes
        const auto& steps = m_kfAnim.steps;
        const KeyframeStep* a = &steps.front();
        const KeyframeStep* b = &steps.back();
        for (std::size_t i = 0; i + 1 < steps.size(); ++i) {
            if (p >= steps[i].t && p <= steps[i + 1].t) {
                a = &steps[i];
                b = &steps[i + 1];
                break;
            }
        }
        const float span = std::max(0.0001f, b->t - a->t);
        const float k = EaseOutCubic(std::clamp((p - a->t) / span, 0.0f, 1.0f));
        auto lerpOpt = [k](const std::optional<float>& v0, const std::optional<float>& v1, float defVal) {
            const float f0 = v0.value_or(defVal);
            const float f1 = v1.value_or(f0);
            return f0 + (f1 - f0) * k;
        };

        m_kfOpacityMul = lerpOpt(a->opacity, b->opacity, 1.0f);
        m_kfScaleMul = lerpOpt(a->scale, b->scale, 1.0f);
        m_kfDx = lerpOpt(a->translateX, b->translateX, 0.0f);
        m_kfDy = lerpOpt(a->translateY, b->translateY, 0.0f);

        if (p >= 1.0f) {
            m_kfActive = false;
            m_kfOpacityMul = 1.0f;
            m_kfScaleMul = 1.0f;
            m_kfDx = 0.0f;
            m_kfDy = 0.0f;
        }
    }
    return changed;
}

void ElementAnimator::ApplyTo(ComputedStyle& style) const noexcept {
    if (m_bg.initialized) style.background = m_bg.current;
    if (m_color.initialized) style.color = m_color.current;
    if (m_borderColor.initialized) style.borderColor = m_borderColor.current;
    if (m_opacity.initialized) style.opacity = m_opacity.current * m_kfOpacityMul;
    if (m_scale.initialized) style.scale = m_scale.current * m_kfScaleMul;
    if (m_translateX.initialized) style.translateX = m_translateX.current + m_kfDx;
    if (m_translateY.initialized) style.translateY = m_translateY.current + m_kfDy;
}

bool ElementAnimator::IsActive() const noexcept {
    return m_bg.active || m_color.active || m_borderColor.active
        || m_opacity.active || m_scale.active || m_translateX.active || m_translateY.active
        || m_kfActive;
}

} // namespace novaui3
