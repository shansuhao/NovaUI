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

struct AnimatorTrackDesc {
    std::string_view cssName;
    void (*snap)(ElementAnimator&, const ComputedStyle&) noexcept;
    void (*animate)(ElementAnimator&, const ComputedStyle&, const TransitionSpec*) noexcept;
    bool (*update)(ElementAnimator&, float) noexcept;
    void (*apply)(const ElementAnimator&, ComputedStyle&) noexcept;
    bool (*isActive)(const ElementAnimator&) noexcept;
};

struct AnimatorTrackTable {
    template <auto TrackPtr, auto StylePtr>
    static constexpr AnimatorTrackDesc Make(std::string_view cssName) noexcept {
        return AnimatorTrackDesc{
            cssName,
            [](ElementAnimator& self, const ComputedStyle& target) noexcept {
                (self.*TrackPtr).Snap(target.*StylePtr);
            },
            [](ElementAnimator& self, const ComputedStyle& target, const TransitionSpec* spec) noexcept {
                (self.*TrackPtr).AnimateTo(target.*StylePtr, spec);
            },
            [](ElementAnimator& self, float dt) noexcept -> bool {
                return (self.*TrackPtr).Update(dt);
            },
            [](const ElementAnimator& self, ComputedStyle& style) noexcept {
                if ((self.*TrackPtr).initialized) {
                    style.*StylePtr = (self.*TrackPtr).current;
                }
            },
            [](const ElementAnimator& self) noexcept -> bool {
                return (self.*TrackPtr).active;
            }
        };
    }

    static const std::vector<AnimatorTrackDesc>& Tracks() {
        static const std::vector<AnimatorTrackDesc> kTracks = {
            Make<&ElementAnimator::m_bg, &ComputedStyle::background>("background"),
            Make<&ElementAnimator::m_color, &ComputedStyle::color>("color"),
            Make<&ElementAnimator::m_borderColor, &ComputedStyle::borderColor>("border-color"),
            Make<&ElementAnimator::m_opacity, &ComputedStyle::opacity>("opacity"),
            Make<&ElementAnimator::m_scale, &ComputedStyle::scale>("scale"),
            Make<&ElementAnimator::m_translateX, &ComputedStyle::translateX>("translate-x"),
            Make<&ElementAnimator::m_translateY, &ComputedStyle::translateY>("translate-y"),
        };
        return kTracks;
    }
};

void ElementAnimator::SyncTargets(const ComputedStyle& targetStyle, bool immediate) {
    for (const auto& track : AnimatorTrackTable::Tracks()) {
        if (immediate) {
            track.snap(*this, targetStyle);
        } else {
            track.animate(*this, targetStyle, FindTransition(targetStyle.transitions, track.cssName));
        }
    }
}

void ElementAnimator::PlayKeyframe(const KeyframeAnimation& anim) {
    if (anim.steps.empty()) return;
    m_kfAnim = anim;
    m_kfElapsed = 0.0f;
    m_kfActive = true;
}

bool ElementAnimator::Update(float dt) {
    bool changed = false;
    for (const auto& track : AnimatorTrackTable::Tracks()) {
        changed |= track.update(*this, dt);
    }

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
    for (const auto& track : AnimatorTrackTable::Tracks()) {
        track.apply(*this, style);
    }
    if (m_kfActive) {
        style.opacity *= m_kfOpacityMul;
        style.scale *= m_kfScaleMul;
        style.translateX += m_kfDx;
        style.translateY += m_kfDy;
    }
}

bool ElementAnimator::IsActive() const noexcept {
    if (m_kfActive) return true;
    for (const auto& track : AnimatorTrackTable::Tracks()) {
        if (track.isActive(*this)) return true;
    }
    return false;
}

} // namespace novaui3
