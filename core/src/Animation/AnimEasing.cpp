#include "NovaUI3/Animation/AnimEasing.h"
#include <algorithm>
#include <cmath>

namespace novaui3::anim {

namespace {
constexpr float kPi = 3.14159265358979323846f;

float BounceOut(float t) noexcept {
    constexpr float n1 = 7.5625f;
    constexpr float d1 = 2.75f;
    if (t < 1.0f / d1) return n1 * t * t;
    if (t < 2.0f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
    if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
    t -= 2.625f / d1;
    return n1 * t * t + 0.984375f;
}
} // namespace

float EvaluateEasing(EasingType type, float rawT) noexcept {
    const float t = std::clamp(rawT, 0.0f, 1.0f);
    switch (type) {
        case EasingType::Linear: return t;
        case EasingType::EaseInQuad: return t * t;
        case EasingType::EaseOutQuad: return 1.0f - (1.0f - t) * (1.0f - t);
        case EasingType::EaseInOutQuad: return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f;
        case EasingType::EaseInCubic: return t * t * t;
        case EasingType::EaseOutCubic: return 1.0f - std::pow(1.0f - t, 3.0f);
        case EasingType::EaseInOutCubic: return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
        case EasingType::EaseInQuart: return t * t * t * t;
        case EasingType::EaseOutQuart: return 1.0f - std::pow(1.0f - t, 4.0f);
        case EasingType::EaseInOutQuart: return t < 0.5f ? 8.0f * t * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 4.0f) * 0.5f;
        case EasingType::EaseInQuint: return t * t * t * t * t;
        case EasingType::EaseOutQuint: return 1.0f - std::pow(1.0f - t, 5.0f);
        case EasingType::EaseInOutQuint: return t < 0.5f ? 16.0f * t * t * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 5.0f) * 0.5f;
        case EasingType::EaseInSine: return 1.0f - std::cos((t * kPi) * 0.5f);
        case EasingType::EaseOutSine: return std::sin((t * kPi) * 0.5f);
        case EasingType::EaseInOutSine: return -(std::cos(kPi * t) - 1.0f) * 0.5f;
        case EasingType::EaseInExpo: return (t <= 0.0f) ? 0.0f : std::pow(2.0f, 10.0f * t - 10.0f);
        case EasingType::EaseOutExpo: return (t >= 1.0f) ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * t);
        case EasingType::EaseInOutExpo:
            if (t <= 0.0f) return 0.0f;
            if (t >= 1.0f) return 1.0f;
            return t < 0.5f ? std::pow(2.0f, 20.0f * t - 10.0f) * 0.5f : (2.0f - std::pow(2.0f, -20.0f * t + 10.0f)) * 0.5f;
        case EasingType::EaseInBack: {
            constexpr float c1 = 1.70158f;
            constexpr float c3 = c1 + 1.0f;
            return c3 * t * t * t - c1 * t * t;
        }
        case EasingType::EaseOutBack: {
            constexpr float c1 = 1.70158f;
            constexpr float c3 = c1 + 1.0f;
            return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
        }
        case EasingType::EaseInOutBack: {
            constexpr float c1 = 1.70158f;
            constexpr float c2 = c1 * 1.525f;
            return t < 0.5f
                ? (std::pow(2.0f * t, 2.0f) * ((c2 + 1.0f) * 2.0f * t - c2)) * 0.5f
                : (std::pow(2.0f * t - 2.0f, 2.0f) * ((c2 + 1.0f) * (t * 2.0f - 2.0f) + c2) + 2.0f) * 0.5f;
        }
        case EasingType::EaseOutElastic: {
            if (t <= 0.0f) return 0.0f;
            if (t >= 1.0f) return 1.0f;
            constexpr float c4 = (2.0f * kPi) / 3.0f;
            return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * c4) + 1.0f;
        }
        case EasingType::EaseOutBounce: return BounceOut(t);
    }
    return t;
}

Vec2 LerpVec2(Vec2 a, Vec2 b, float t) noexcept {
    return Vec2{AnimMath::Lerp(a.x, b.x, t), AnimMath::Lerp(a.y, b.y, t)};
}

Rect LerpRect(const Rect& a, const Rect& b, float t) noexcept {
    return Rect{
        AnimMath::Lerp(a.x, b.x, t),
        AnimMath::Lerp(a.y, b.y, t),
        AnimMath::Lerp(a.w, b.w, t),
        AnimMath::Lerp(a.h, b.h, t)
    };
}

} // namespace novaui3::anim
