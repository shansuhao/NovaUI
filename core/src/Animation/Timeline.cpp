#include "NovaUI3/Animation/Timeline.h"
#include <algorithm>

namespace novaui3::anim {

void Timeline::AddFloatTrack(TypedKeyframeTrack<float> track, std::function<void(float)> setter) {
    m_floatTracks.push_back(FloatBinding{std::move(track), std::move(setter)});
}

void Timeline::AddColorTrack(TypedKeyframeTrack<Color> track, std::function<void(Color)> setter) {
    m_colorTracks.push_back(ColorBinding{std::move(track), std::move(setter)});
}

void Timeline::AddVec2Track(TypedKeyframeTrack<Vec2> track, std::function<void(Vec2)> setter) {
    m_vec2Tracks.push_back(Vec2Binding{std::move(track), std::move(setter)});
}

float Timeline::Duration() const noexcept {
    if (m_durationOverride > 0.0f) return m_durationOverride;
    float d = 0.0f;
    for (const auto& b : m_floatTracks) d = std::max(d, b.track.Duration());
    for (const auto& b : m_colorTracks) d = std::max(d, b.track.Duration());
    for (const auto& b : m_vec2Tracks) d = std::max(d, b.track.Duration());
    for (const auto& e : m_events.Markers()) d = std::max(d, e.timeSec);
    return d;
}

void Timeline::Play() {
    if (m_state == PlaybackState::Stopped) {
        m_time = 0.0f;
        m_direction = 1;
        m_loopCount = 0;
        m_firstTick = true;
    }
    m_state = PlaybackState::Playing;
}

void Timeline::Stop() noexcept {
    m_state = PlaybackState::Stopped;
    m_time = 0.0f;
    m_direction = 1;
    m_firstTick = true;
}

void Timeline::Seek(float timeSec) {
    const float dur = Duration();
    m_time = (dur > 0.0f) ? std::clamp(timeSec, 0.0f, dur) : 0.0f;
    ApplyAll(m_time);
}

void Timeline::ApplyAll(float t) const {
    for (const auto& b : m_floatTracks) {
        if (b.setter) b.setter(b.track.Evaluate(t, LoopMode::Once));
    }
    for (const auto& b : m_colorTracks) {
        if (b.setter) b.setter(b.track.Evaluate(t, LoopMode::Once));
    }
    for (const auto& b : m_vec2Tracks) {
        if (b.setter) b.setter(b.track.Evaluate(t, LoopMode::Once));
    }
}

bool Timeline::Tick(float dt) {
    if (m_state != PlaybackState::Playing) return false;
    const float dur = Duration();
    if (dur <= 0.0f) {
        m_state = PlaybackState::Stopped;
        m_onCompleted.Broadcast();
        return false;
    }

    const float prev = m_time;
    const float step = std::max(0.0f, dt) * m_playbackRate * static_cast<float>(m_direction);
    float next = prev + step;
    const bool includeStart = m_firstTick;
    m_firstTick = false;

    if (m_direction > 0) {
        if (next >= dur) {
            m_events.DispatchForward(prev, dur, includeStart);
            if (m_loopMode == LoopMode::Once) {
                m_time = dur;
                ApplyAll(m_time);
                m_state = PlaybackState::Stopped;
                m_onCompleted.Broadcast();
                return false;
            }
            if (m_loopMode == LoopMode::Loop) {
                ++m_loopCount;
                m_time = std::fmod(next, dur);
                m_onLooped.Broadcast(m_loopCount);
                m_events.DispatchForward(0.0f, m_time, true);
            } else {
                m_direction = -1;
                m_time = std::max(0.0f, dur - (next - dur));
                m_events.DispatchBackward(dur, m_time);
            }
        } else {
            m_time = next;
            m_events.DispatchForward(prev, m_time, includeStart);
        }
    } else {
        if (next <= 0.0f) {
            m_events.DispatchBackward(prev, 0.0f);
            ++m_loopCount;
            m_direction = 1;
            m_time = std::min(dur, -next);
            m_onLooped.Broadcast(m_loopCount);
            m_events.DispatchForward(0.0f, m_time, false);
        } else {
            m_time = next;
            m_events.DispatchBackward(prev, m_time);
        }
    }

    ApplyAll(m_time);
    return true;
}

} // namespace novaui3::anim
