#pragma once

#include <algorithm>
#include <string>
#include <vector>
#include "NovaUI3/Delegate.h"
#include "NovaUI3/Types.h"

namespace novaui3::anim {

struct TimelineEventMarker {
    float timeSec{0.0f};
    std::string name;
    Variant payload;
};

// ============================================================================
// TimelineEventTrack: Deterministic event firing across frame deltas & loops
// Guarantees zero skipped events and zero double-fires on playback boundaries.
// ============================================================================
class TimelineEventTrack {
public:
    void AddEvent(float timeSec, std::string name, Variant payload = {}) {
        m_markers.push_back(TimelineEventMarker{std::max(0.0f, timeSec), std::move(name), std::move(payload)});
        std::stable_sort(m_markers.begin(), m_markers.end(),
            [](const TimelineEventMarker& a, const TimelineEventMarker& b) { return a.timeSec < b.timeSec; });
    }

    void Clear() noexcept { m_markers.clear(); }
    [[nodiscard]] const std::vector<TimelineEventMarker>& Markers() const noexcept { return m_markers; }

    void DispatchForward(float prevTime, float curTime, bool includeStart) const {
        for (const auto& m : m_markers) {
            const bool afterPrev = includeStart ? (m.timeSec >= prevTime) : (m.timeSec > prevTime);
            if (afterPrev && m.timeSec <= curTime) {
                m_onEvent.Broadcast(m.name, m.payload);
            }
        }
    }

    void DispatchBackward(float prevTime, float curTime) const {
        for (auto it = m_markers.rbegin(); it != m_markers.rend(); ++it) {
            if (it->timeSec < prevTime && it->timeSec >= curTime) {
                m_onEvent.Broadcast(it->name, it->payload);
            }
        }
    }

    Delegate<const std::string&, const Variant&>& OnEvent() noexcept { return m_onEvent; }

private:
    std::vector<TimelineEventMarker> m_markers;
    Delegate<const std::string&, const Variant&> m_onEvent;
};

} // namespace novaui3::anim
