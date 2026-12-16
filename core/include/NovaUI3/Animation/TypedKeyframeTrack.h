#pragma once

#include <algorithm>
#include <cmath>
#include <vector>
#include "NovaUI3/Animation/AnimEasing.h"

namespace novaui3::anim {

template <typename T>
struct TypedKeyframe {
    float timeSec{0.0f};
    T value{};
    EasingType easing{EasingType::EaseOutCubic};
};

template <typename T>
class TypedKeyframeTrack {
public:
    void AddKeyframe(float timeSec, const T& value, EasingType easing = EasingType::EaseOutCubic) {
        m_frames.push_back(TypedKeyframe<T>{std::max(0.0f, timeSec), value, easing});
        std::stable_sort(m_frames.begin(), m_frames.end(),
            [](const TypedKeyframe<T>& a, const TypedKeyframe<T>& b) { return a.timeSec < b.timeSec; });
    }

    void Clear() noexcept { m_frames.clear(); }
    [[nodiscard]] bool Empty() const noexcept { return m_frames.empty(); }
    [[nodiscard]] float Duration() const noexcept { return m_frames.empty() ? 0.0f : m_frames.back().timeSec; }

    [[nodiscard]] T Evaluate(float timeSec, LoopMode loop = LoopMode::Once) const noexcept {
        if (m_frames.empty()) return T{};
        if (m_frames.size() == 1 || Duration() <= 0.0f) return m_frames.front().value;

        const float dur = Duration();
        float t = timeSec;
        if (loop == LoopMode::Loop) {
            t = std::fmod(std::fmod(t, dur) + dur, dur);
        } else if (loop == LoopMode::PingPong) {
            const float cycle = dur * 2.0f;
            float m = std::fmod(std::fmod(t, cycle) + cycle, cycle);
            t = (m <= dur) ? m : (cycle - m);
        } else {
            t = std::clamp(t, m_frames.front().timeSec, dur);
        }

        if (t <= m_frames.front().timeSec) return m_frames.front().value;
        if (t >= m_frames.back().timeSec) return m_frames.back().value;

        for (std::size_t i = 0; i + 1 < m_frames.size(); ++i) {
            const auto& a = m_frames[i];
            const auto& b = m_frames[i + 1];
            if (t >= a.timeSec && t <= b.timeSec) {
                const float span = b.timeSec - a.timeSec;
                const float localT = (span > 1e-6f) ? ((t - a.timeSec) / span) : 1.0f;
                const float eased = EvaluateEasing(b.easing, localT);
                return AnimLerpTraits<T>::Lerp(a.value, b.value, eased);
            }
        }
        return m_frames.back().value;
    }

private:
    std::vector<TypedKeyframe<T>> m_frames;
};

} // namespace novaui3::anim
