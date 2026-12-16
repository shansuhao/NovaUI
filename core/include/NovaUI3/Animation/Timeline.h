#pragma once

#include <functional>
#include <string>
#include <vector>
#include "NovaUI3/Animation/TimelineEventTrack.h"
#include "NovaUI3/Animation/TypedKeyframeTrack.h"
#include "NovaUI3/Delegate.h"

namespace novaui3::anim {

enum class PlaybackState : std::uint8_t {
    Stopped = 0,
    Playing,
    Paused
};

// ============================================================================
// Timeline: Multi-Track Keyframe + Event Scheduler (Once / Loop / PingPong)
// ============================================================================
class Timeline {
public:
    explicit Timeline(std::string name = {}) : m_name(std::move(name)) {}

    void AddFloatTrack(TypedKeyframeTrack<float> track, std::function<void(float)> setter);
    void AddColorTrack(TypedKeyframeTrack<Color> track, std::function<void(Color)> setter);
    void AddVec2Track(TypedKeyframeTrack<Vec2> track, std::function<void(Vec2)> setter);
    TimelineEventTrack& Events() noexcept { return m_events; }

    void SetLoopMode(LoopMode mode) noexcept { m_loopMode = mode; }
    void SetPlaybackRate(float rate) noexcept { m_playbackRate = rate; }
    void SetDurationOverride(float durSec) noexcept { m_durationOverride = durSec; }

    void Play();
    void Pause() noexcept { if (m_state == PlaybackState::Playing) m_state = PlaybackState::Paused; }
    void Stop() noexcept;
    void Seek(float timeSec);
    bool Tick(float dt);

    [[nodiscard]] const std::string& Name() const noexcept { return m_name; }
    [[nodiscard]] PlaybackState State() const noexcept { return m_state; }
    [[nodiscard]] float CurrentTime() const noexcept { return m_time; }
    [[nodiscard]] float Duration() const noexcept;
    [[nodiscard]] bool IsPlaying() const noexcept { return m_state == PlaybackState::Playing; }

    Delegate<>& OnCompleted() noexcept { return m_onCompleted; }
    Delegate<int>& OnLooped() noexcept { return m_onLooped; }

private:
    struct FloatBinding { TypedKeyframeTrack<float> track; std::function<void(float)> setter; };
    struct ColorBinding { TypedKeyframeTrack<Color> track; std::function<void(Color)> setter; };
    struct Vec2Binding { TypedKeyframeTrack<Vec2> track; std::function<void(Vec2)> setter; };

    void ApplyAll(float t) const;

    std::string m_name;
    std::vector<FloatBinding> m_floatTracks;
    std::vector<ColorBinding> m_colorTracks;
    std::vector<Vec2Binding> m_vec2Tracks;
    TimelineEventTrack m_events;

    PlaybackState m_state{PlaybackState::Stopped};
    LoopMode m_loopMode{LoopMode::Once};
    float m_time{0.0f};
    float m_playbackRate{1.0f};
    float m_durationOverride{0.0f};
    int m_direction{1};
    int m_loopCount{0};
    bool m_firstTick{true};

    Delegate<> m_onCompleted;
    Delegate<int> m_onLooped;
};

} // namespace novaui3::anim
