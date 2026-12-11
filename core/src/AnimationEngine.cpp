#include "NovaUI3/AnimationEngine.h"
#include <algorithm>
#include <cmath>

namespace novaui3 {

// ============================================================================
// Layer 1: AnimMath & Solvers
// ============================================================================
float AnimMath::Lerp(float a, float b, float t) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    return a + (b - a) * t;
}

float AnimMath::CubicBezier(float t, float p1x, float p1y, float p2x, float p2y) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    // Solve x(u) = t via 5 Newton-Raphson iterations
    auto sampleX = [p1x, p2x](float u) {
        const float inv = 1.0f - u;
        return 3.0f * inv * inv * u * p1x + 3.0f * inv * u * u * p2x + u * u * u;
    };
    auto sampleDX = [p1x, p2x](float u) {
        const float inv = 1.0f - u;
        return 3.0f * inv * inv * p1x + 6.0f * inv * u * (p2x - p1x) + 3.0f * u * u * (1.0f - p2x);
    };
    auto sampleY = [p1y, p2y](float u) {
        const float inv = 1.0f - u;
        return 3.0f * inv * inv * u * p1y + 3.0f * inv * u * u * p2y + u * u * u;
    };

    float u = t;
    for (int i = 0; i < 5; ++i) {
        const float err = sampleX(u) - t;
        const float dx = sampleDX(u);
        if (std::fabs(dx) < 1e-6f) break;
        u = std::clamp(u - err / dx, 0.0f, 1.0f);
    }
    return sampleY(u);
}

Color AnimMath::PremulColorLerp(Color c0, Color c1, float t) noexcept {
    t = std::clamp(t, 0.0f, 1.0f);
    const float a0 = static_cast<float>(c0.a) / 255.0f;
    const float a1 = static_cast<float>(c1.a) / 255.0f;
    const float a  = a0 + (a1 - a0) * t;
    if (a <= 1e-5f) return Color::Transparent();

    const float r = (static_cast<float>(c0.r) * a0 * (1.0f - t) + static_cast<float>(c1.r) * a1 * t) / a;
    const float g = (static_cast<float>(c0.g) * a0 * (1.0f - t) + static_cast<float>(c1.g) * a1 * t) / a;
    const float b = (static_cast<float>(c0.b) * a0 * (1.0f - t) + static_cast<float>(c1.b) * a1 * t) / a;

    return Color(
        static_cast<std::uint8_t>(std::clamp(std::lround(r), 0l, 255l)),
        static_cast<std::uint8_t>(std::clamp(std::lround(g), 0l, 255l)),
        static_cast<std::uint8_t>(std::clamp(std::lround(b), 0l, 255l)),
        static_cast<std::uint8_t>(std::clamp(std::lround(a * 255.0f), 0l, 255l)));
}

bool AnimMath::StepSpring4Substeps(SpringState& state, float target, const SpringConfig& cfg, float dt) noexcept {
    const float mass = std::max(cfg.mass, 0.001f);
    const float subDt = std::clamp(dt, 0.0f, AnimationClock::kMaxDtSec) * 0.25f;
    for (int s = 0; s < 4; ++s) {
        const float force = -cfg.stiffness * (state.value - target) - cfg.damping * state.velocity;
        const float accel = force / mass;
        state.velocity += accel * subDt;
        state.value += state.velocity * subDt;
    }

    if (std::fabs(state.value - target) <= cfg.restEpsilon && std::fabs(state.velocity) <= cfg.restEpsilon) {
        state.value = target;
        state.velocity = 0.0f;
        return true; // settled
    }
    return false;
}

bool AnimMath::StepDecay(SpringState& state, float friction, float dt, float restVel) noexcept {
    dt = std::clamp(dt, 0.0f, AnimationClock::kMaxDtSec);
    const float factor = std::exp(-std::max(friction, 0.01f) * dt);
    state.velocity *= factor;
    state.value += state.velocity * dt;
    if (std::fabs(state.velocity) <= restVel) {
        state.velocity = 0.0f;
        return true;
    }
    return false;
}

float AnimMath::RubberBand(float offset, float dimension, float c) noexcept {
    if (dimension <= 0.0f) return 0.0f;
    const float sign = (offset < 0.0f) ? -1.0f : 1.0f;
    const float x = std::fabs(offset);
    return sign * (1.0f - (1.0f / ((x * c / dimension) + 1.0f))) * dimension;
}

// ============================================================================
// Layer 2: KeyframeTrack
// ============================================================================
void KeyframeTrack::AddKeyframe(const Keyframe& kf) {
    m_frames.push_back(kf);
    std::stable_sort(m_frames.begin(), m_frames.end(),
                     [](const Keyframe& a, const Keyframe& b) { return a.timeSec < b.timeSec; });
}

float KeyframeTrack::Duration() const noexcept {
    return m_frames.empty() ? 0.0f : m_frames.back().timeSec;
}

float KeyframeTrack::Evaluate(float timeSec) const noexcept {
    if (m_frames.empty()) return 0.0f;
    if (timeSec <= m_frames.front().timeSec) return m_frames.front().value;
    if (timeSec >= m_frames.back().timeSec) return m_frames.back().value;

    for (std::size_t i = 0; i + 1 < m_frames.size(); ++i) {
        const auto& a = m_frames[i];
        const auto& b = m_frames[i + 1];
        if (timeSec >= a.timeSec && timeSec <= b.timeSec) {
            const float span = std::max(b.timeSec - a.timeSec, 1e-6f);
            const float rawT = (timeSec - a.timeSec) / span;
            const float eased = AnimMath::CubicBezier(rawT, b.p1x, b.p1y, b.p2x, b.p2y);
            return AnimMath::Lerp(a.value, b.value, eased);
        }
    }
    return m_frames.back().value;
}

// ============================================================================
// Layer 4: AnimationClock & ActiveTrackScheduler
// ============================================================================
float AnimationClock::ResolveDt(float rawDt, TimeChannel channel) const noexcept {
    const float clamped = std::clamp(rawDt, 0.0f, kMaxDtSec);
    switch (channel) {
        case TimeChannel::Game_Scaled:
            return clamped * std::max(gameTimeScale, 0.0f);
        case TimeChannel::UI_Unscaled:
        case TimeChannel::RealTime:
        default:
            return clamped;
    }
}

std::uint64_t AnimationEngine::StartSpring(
    ElementHandle target,
    AnimProperty prop,
    float fromValue,
    float toValue,
    SpringConfig cfg,
    ConflictPolicy policy,
    TimeChannel channel,
    TrackDelegates delegates,
    float delaySec) {
    // Conflict arbitration against existing tracks on same (target, prop)
    for (auto it = m_tracks.begin(); it != m_tracks.end();) {
        if (it->target == target && it->property == prop) {
            if (policy == ConflictPolicy::Retarget && it->isSpring) {
                // Inherit live position & velocity -> ZERO jump!
                it->targetValue = toValue;
                it->springCfg = cfg;
                it->channel = channel;
                it->delaySec = delaySec;
                if (delegates.onUpdate) it->delegates.onUpdate = std::move(delegates.onUpdate);
                if (delegates.onComplete) it->delegates.onComplete = std::move(delegates.onComplete);
                if (delegates.onCancel) it->delegates.onCancel = std::move(delegates.onCancel);
                return it->trackId;
            }
            if (policy == ConflictPolicy::Replace) {
                if (it->delegates.onCancel) it->delegates.onCancel();
                it = m_tracks.erase(it);
                continue;
            }
        }
        ++it;
    }

    ActiveTrack tr;
    tr.trackId = m_nextTrackId++;
    tr.target = target;
    tr.property = prop;
    tr.channel = channel;
    tr.isSpring = true;
    tr.delaySec = std::max(0.0f, delaySec);
    tr.spring = SpringState{fromValue, 0.0f};
    tr.targetValue = toValue;
    tr.springCfg = cfg;
    tr.delegates = std::move(delegates);
    m_tracks.push_back(std::move(tr));
    return m_tracks.back().trackId;
}

std::uint64_t AnimationEngine::StartKeyframes(
    ElementHandle target,
    AnimProperty prop,
    KeyframeTrack track,
    ConflictPolicy policy,
    TimeChannel channel,
    bool loop,
    float delaySec,
    TrackDelegates delegates) {
    if (policy == ConflictPolicy::Replace) {
        for (auto it = m_tracks.begin(); it != m_tracks.end();) {
            if (it->target == target && it->property == prop) {
                if (it->delegates.onCancel) it->delegates.onCancel();
                it = m_tracks.erase(it);
                continue;
            }
            ++it;
        }
    }

    ActiveTrack tr;
    tr.trackId = m_nextTrackId++;
    tr.target = target;
    tr.property = prop;
    tr.channel = channel;
    tr.isSpring = false;
    tr.loop = loop;
    tr.delaySec = std::max(0.0f, delaySec);
    tr.durationSec = track.Duration();
    tr.keyframes = std::move(track);
    tr.delegates = std::move(delegates);
    m_tracks.push_back(std::move(tr));
    return m_tracks.back().trackId;
}

bool AnimationEngine::SeekTrack(std::uint64_t trackId, float tSec) {
    for (auto& tr : m_tracks) {
        if (tr.trackId == trackId && !tr.isSpring) {
            tr.elapsedSec = std::clamp(tSec, 0.0f, tr.durationSec);
            const float val = tr.keyframes.Evaluate(tr.elapsedSec);
            if (tr.delegates.onUpdate) tr.delegates.onUpdate(val, ClassifyAnimProperty(tr.property));
            return true;
        }
    }
    return false;
}

void AnimationEngine::CancelTarget(ElementHandle target) {
    for (auto it = m_tracks.begin(); it != m_tracks.end();) {
        if (it->target == target) {
            if (it->delegates.onCancel) it->delegates.onCancel();
            it = m_tracks.erase(it);
        } else {
            ++it;
        }
    }
}

void AnimationEngine::CancelAll() {
    auto list = std::move(m_tracks);
    m_tracks.clear();
    for (auto& tr : list) {
        if (tr.delegates.onCancel) tr.delegates.onCancel();
    }
}

float AnimationEngine::QueryVelocity(ElementHandle target, AnimProperty prop) const noexcept {
    for (const auto& tr : m_tracks) {
        if (tr.target == target && tr.property == prop && tr.isSpring) {
            return tr.spring.velocity;
        }
    }
    return 0.0f;
}

AnimationTickSummary AnimationEngine::Tick(float rawDt) {
    AnimationTickSummary summary{};
    if (m_tracks.empty()) return summary;

    for (std::size_t i = 0; i < m_tracks.size();) {
        auto& tr = m_tracks[i];

        // Anti-UAF guard: silently auto-cancel if ElementHandle is no longer alive
        if (m_registry && tr.target.Valid() && !m_registry->IsAlive(tr.target)) {
            if (tr.delegates.onCancel) tr.delegates.onCancel();
            m_tracks.erase(m_tracks.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }

        const float dt = m_clock.ResolveDt(rawDt, tr.channel);
        if (tr.delaySec > 0.0f) {
            tr.delaySec -= dt;
            ++i;
            continue;
        }

        if (!tr.started) {
            tr.started = true;
            if (tr.delegates.onStart) tr.delegates.onStart();
        }

        const AnimDirtyClass dirtyClass = ClassifyAnimProperty(tr.property);
        bool finished = false;
        float currentVal = 0.0f;

        if (m_clock.reducedMotion) {
            // ReducedMotion: snap/fast-complete within <= 80ms
            tr.elapsedSec += dt;
            const float t = std::clamp(tr.elapsedSec / 0.08f, 0.0f, 1.0f);
            if (tr.isSpring) {
                currentVal = AnimMath::Lerp(tr.spring.value, tr.targetValue, t);
                tr.spring.value = currentVal;
                finished = (t >= 1.0f);
            } else {
                currentVal = tr.keyframes.Evaluate(tr.durationSec * t);
                finished = (t >= 1.0f);
            }
        } else if (tr.isSpring) {
            finished = AnimMath::StepSpring4Substeps(tr.spring, tr.targetValue, tr.springCfg, dt);
            currentVal = tr.spring.value;
        } else {
            tr.elapsedSec += dt;
            if (tr.loop && tr.durationSec > 0.0f && tr.elapsedSec >= tr.durationSec) {
                tr.elapsedSec = std::fmod(tr.elapsedSec, tr.durationSec);
            }
            currentVal = tr.keyframes.Evaluate(tr.elapsedSec);
            finished = (!tr.loop && tr.elapsedSec >= tr.durationSec);
        }

        if (dirtyClass == AnimDirtyClass::PaintOnly) ++summary.paintOnlyUpdates;
        else ++summary.layoutAffectingUpdates;

        if (tr.delegates.onUpdate) tr.delegates.onUpdate(currentVal, dirtyClass);

        if (finished) {
            auto completeFn = std::move(tr.delegates.onComplete);
            m_tracks.erase(m_tracks.begin() + static_cast<std::ptrdiff_t>(i));
            if (completeFn) completeFn();
        } else {
            ++i;
        }
    }

    summary.hasActiveTracks = !m_tracks.empty();
    return summary;
}

} // namespace novaui3
