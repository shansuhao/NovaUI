#pragma once

#include <cstdint>
#include "NovaUI3/AnimationEngine.h"
#include "NovaUI3/Types.h"

namespace novaui3::anim {

enum class EasingType : std::uint8_t {
    Linear = 0,
    EaseInQuad, EaseOutQuad, EaseInOutQuad,
    EaseInCubic, EaseOutCubic, EaseInOutCubic,
    EaseInQuart, EaseOutQuart, EaseInOutQuart,
    EaseInQuint, EaseOutQuint, EaseInOutQuint,
    EaseInSine, EaseOutSine, EaseInOutSine,
    EaseInExpo, EaseOutExpo, EaseInOutExpo,
    EaseInBack, EaseOutBack, EaseInOutBack,
    EaseOutElastic,
    EaseOutBounce
};

enum class LoopMode : std::uint8_t {
    Once = 0,
    Loop,
    PingPong
};

[[nodiscard]] float EvaluateEasing(EasingType type, float t) noexcept;
[[nodiscard]] Vec2 LerpVec2(Vec2 a, Vec2 b, float t) noexcept;
[[nodiscard]] Rect LerpRect(const Rect& a, const Rect& b, float t) noexcept;

// Generic interpolation traits for TypedKeyframeTrack<T>
template <typename T>
struct AnimLerpTraits {
    static T Lerp(const T& a, const T& b, float t) noexcept {
        return static_cast<T>(a + (b - a) * t);
    }
};

template <>
struct AnimLerpTraits<float> {
    static float Lerp(float a, float b, float t) noexcept { return AnimMath::Lerp(a, b, t); }
};

template <>
struct AnimLerpTraits<Vec2> {
    static Vec2 Lerp(const Vec2& a, const Vec2& b, float t) noexcept { return LerpVec2(a, b, t); }
};

template <>
struct AnimLerpTraits<Color> {
    static Color Lerp(const Color& a, const Color& b, float t) noexcept { return AnimMath::PremulColorLerp(a, b, t); }
};

template <>
struct AnimLerpTraits<Rect> {
    static Rect Lerp(const Rect& a, const Rect& b, float t) noexcept { return LerpRect(a, b, t); }
};

} // namespace novaui3::anim
