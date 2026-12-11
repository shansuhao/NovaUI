#pragma once

#include <cstdint>
#include <functional>
#include <vector>
#include "NovaUI3/Primitives.h"

namespace novaui3 {

// ============================================================================
// Layer 1: AnimMath & Solvers (Lerp, CubicBezier, PremulColor, 4-Substep Spring, Decay, RubberBand)
// ============================================================================
struct SpringConfig {
    float stiffness{380.0f};
    float damping{26.0f};
    float mass{1.0f};
    float restEpsilon{0.001f};
};

struct SpringState {
    float value{0.0f};
    float velocity{0.0f};
};

class AnimMath {
public:
    [[nodiscard]] static float Lerp(float a, float b, float t) noexcept;
    [[nodiscard]] static float CubicBezier(float t, float p1x, float p1y, float p2x, float p2y) noexcept;
    [[nodiscard]] static Color PremulColorLerp(Color c0, Color c1, float t) noexcept;

    // 4-substep Semi-Implicit Euler ODE for unconditionally smooth 60/120Hz springs
    static bool StepSpring4Substeps(SpringState& state, float target, const SpringConfig& cfg, float dt) noexcept;

    // Inertial scroll decay
    static bool StepDecay(SpringState& state, float friction, float dt, float restVel = 0.05f) noexcept;

    // iOS-style rubber-band overscroll resistance
    [[nodiscard]] static float RubberBand(float offset, float dimension, float c = 0.55f) noexcept;
};

// ============================================================================
// Layer 2: PropertyBinder & KeyframeTrack (ElementHandle anti-UAF + PaintOnly/LayoutAffecting split)
// ============================================================================
enum class AnimProperty : std::uint8_t {
    Opacity = 0,     // PaintOnly
    Scale,           // PaintOnly
    TranslateX,      // PaintOnly
    TranslateY,      // PaintOnly
    Width,           // LayoutAffecting
    Height           // LayoutAffecting
};

enum class AnimDirtyClass : std::uint8_t {
    PaintOnly = 0,       // Routes to DirtyFlags::Paint (0 Yoga relayouts!)
    LayoutAffecting      // Routes to DirtyFlags::Layout
};

[[nodiscard]] constexpr AnimDirtyClass ClassifyAnimProperty(AnimProperty prop) noexcept {
    switch (prop) {
        case AnimProperty::Width:
        case AnimProperty::Height:
            return AnimDirtyClass::LayoutAffecting;
        default:
            return AnimDirtyClass::PaintOnly;
    }
}

struct Keyframe {
    float timeSec{0.0f};
    float value{0.0f};
    float p1x{0.22f}, p1y{1.0f}, p2x{0.36f}, p2y{1.0f}; // Cubic-bezier segment easing
};

class KeyframeTrack {
public:
    void AddKeyframe(const Keyframe& kf);
    [[nodiscard]] float Evaluate(float timeSec) const noexcept;
    [[nodiscard]] float Duration() const noexcept;

private:
    std::vector<Keyframe> m_frames;
};

// ============================================================================
// Layer 3 & Layer 4: Conflict Arbitration, TimeChannels, Clock & ActiveTrackScheduler
// ============================================================================
enum class ConflictPolicy : std::uint8_t {
    Retarget = 0, // Preserves current live velocity & position -> zero jump on interruption
    Replace,      // Cancels existing track immediately and starts fresh
    Additive      // Layers offset on top of active track
};

enum class TimeChannel : std::uint8_t {
    UI_Unscaled = 0, // Unaffected by game pause / bullet-time
    Game_Scaled,     // Scales with gameplay timeScale
    RealTime         // Wall-clock continuous
};

struct TrackDelegates {
    std::function<void()> onStart;
    std::function<void(float value, AnimDirtyClass dirtyClass)> onUpdate;
    std::function<void()> onComplete;
    std::function<void()> onCancel;
};

struct AnimationClock {
    static constexpr float kMaxDtSec = 0.05f; // Hard clamp against debugger/sleep spikes

    float gameTimeScale{1.0f};
    bool reducedMotion{false};

    [[nodiscard]] float ResolveDt(float rawDt, TimeChannel channel) const noexcept;
};

struct ActiveTrack {
    std::uint64_t trackId{0};
    ElementHandle target{};
    AnimProperty property{AnimProperty::Opacity};
    TimeChannel channel{TimeChannel::UI_Unscaled};
    bool isSpring{true};
    bool started{false};
    bool loop{false};
    float delaySec{0.0f};
    float elapsedSec{0.0f};
    float durationSec{0.25f};

    // Spring state
    SpringState spring{};
    float targetValue{0.0f};
    SpringConfig springCfg{};

    // Keyframe state
    KeyframeTrack keyframes;

    TrackDelegates delegates;
};

struct AnimationTickSummary {
    bool hasActiveTracks{false}; // false => Desktop host can sleep at 0fps!
    std::size_t paintOnlyUpdates{0};
    std::size_t layoutAffectingUpdates{0};
};

class AnimationEngine {
public:
    explicit AnimationEngine(const ElementHandleRegistry* registry = nullptr)
        : m_registry(registry) {}

    void SetRegistry(const ElementHandleRegistry* registry) noexcept { m_registry = registry; }
    [[nodiscard]] AnimationClock& Clock() noexcept { return m_clock; }
    [[nodiscard]] const AnimationClock& Clock() const noexcept { return m_clock; }

    // Starts or interrupts a spring track with Retarget / Replace / Additive arbitration
    std::uint64_t StartSpring(
        ElementHandle target,
        AnimProperty prop,
        float fromValue,
        float toValue,
        SpringConfig cfg = {},
        ConflictPolicy policy = ConflictPolicy::Retarget,
        TimeChannel channel = TimeChannel::UI_Unscaled,
        TrackDelegates delegates = {},
        float delaySec = 0.0f);

    // Starts a keyframe timeline track (supports stagger via delaySec and loop)
    std::uint64_t StartKeyframes(
        ElementHandle target,
        AnimProperty prop,
        KeyframeTrack track,
        ConflictPolicy policy = ConflictPolicy::Replace,
        TimeChannel channel = TimeChannel::UI_Unscaled,
        bool loop = false,
        float delaySec = 0.0f,
        TrackDelegates delegates = {});

    // Gesture scrubbing: directly seeks an active keyframe track to tSec
    bool SeekTrack(std::uint64_t trackId, float tSec);

    void CancelTarget(ElementHandle target);
    void CancelAll();

    // Ticks all active tracks; auto-cancels dead ElementHandles; returns 0fps sleep hint
    AnimationTickSummary Tick(float rawDt);

    [[nodiscard]] std::size_t ActiveTrackCount() const noexcept { return m_tracks.size(); }
    [[nodiscard]] bool IsIdle() const noexcept { return m_tracks.empty(); }

    // Query live velocity for testing Retarget continuity
    [[nodiscard]] float QueryVelocity(ElementHandle target, AnimProperty prop) const noexcept;

private:
    const ElementHandleRegistry* m_registry{nullptr};
    AnimationClock m_clock{};
    std::uint64_t m_nextTrackId{1};
    std::vector<ActiveTrack> m_tracks;
};

} // namespace novaui3
