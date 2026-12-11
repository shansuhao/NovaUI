#include "NovaUI3IO/IOEngine.h"
#include <algorithm>
#include <cmath>

namespace novaui3::io {

// ============================================================================
// InputActionMap
// ============================================================================
void InputActionMap::Bind(DeviceKind kind, std::uint32_t code, std::string actionId, bool isAnalog, float deadzone) {
    m_bindings[MakeKey(kind, code)] = ActionBinding{std::move(actionId), std::clamp(deadzone, 0.0f, 0.95f), isAnalog};
}

void InputActionMap::Unbind(DeviceKind kind, std::uint32_t code) {
    m_bindings.erase(MakeKey(kind, code));
}

void InputActionMap::Clear() {
    m_bindings.clear();
}

std::optional<LogicalActionEvent> InputActionMap::Resolve(const RawInputPacket& packet) const {
    auto it = m_bindings.find(MakeKey(packet.kind, packet.code));
    if (it == m_bindings.end()) return std::nullopt;

    const auto& b = it->second;
    float value = packet.analogValue;
    if (b.isAnalog) {
        const float mag = std::fabs(value);
        if (mag < b.deadzone) {
            return std::nullopt; // Filtered by deadzone
        }
        // Rescale smooth active range [deadzone..1] -> [0..1]
        const float sign = (value < 0.0f) ? -1.0f : 1.0f;
        value = sign * std::clamp((mag - b.deadzone) / std::max(1.0f - b.deadzone, 1e-4f), 0.0f, 1.0f);
    } else {
        value = packet.pressed ? 1.0f : 0.0f;
    }

    LogicalActionEvent ev{};
    ev.actionId    = b.actionId;
    ev.deviceId    = packet.deviceId;
    ev.kind        = packet.kind;
    ev.value       = value;
    ev.pressed     = packet.pressed || (b.isAnalog && std::fabs(value) > 0.0f);
    ev.timestampUs = packet.timestampUs;
    ev.rawPayload  = packet.rawPayload;
    return ev;
}

// ============================================================================
// IOEngine
// ============================================================================
void IOEngine::RegisterInputDevice(std::shared_ptr<IInputDevice> device) {
    if (!device) return;
    const auto desc = device->Descriptor();
    m_inputDevices.push_back(std::move(device));
    if (m_onConnected) m_onConnected(desc);
}

void IOEngine::UnregisterInputDevice(std::uint32_t deviceId) {
    for (auto it = m_inputDevices.begin(); it != m_inputDevices.end();) {
        const auto desc = (*it)->Descriptor();
        if (desc.deviceId == deviceId) {
            it = m_inputDevices.erase(it);
            if (m_onDisconnected) m_onDisconnected(desc);
        } else {
            ++it;
        }
    }
}

void IOEngine::RegisterOutputDevice(std::shared_ptr<IOutputDevice> device) {
    if (!device) return;
    const auto desc = device->Descriptor();
    m_outputDevices.push_back(std::move(device));
    if (m_onConnected) m_onConnected(desc);
}

void IOEngine::UnregisterOutputDevice(std::uint32_t deviceId) {
    for (auto it = m_outputDevices.begin(); it != m_outputDevices.end();) {
        const auto desc = (*it)->Descriptor();
        if (desc.deviceId == deviceId) {
            it = m_outputDevices.erase(it);
            if (m_onDisconnected) m_onDisconnected(desc);
        } else {
            ++it;
        }
    }
}

void IOEngine::PushExternalEvent(RawInputPacket packet) {
    std::lock_guard<std::mutex> lock(m_queueMutex);
    m_externalQueue.push_back(std::move(packet));
}

void IOEngine::EnqueueReplayEvents(const std::vector<LogicalActionEvent>& events) {
    std::lock_guard<std::mutex> lock(m_queueMutex);
    m_replayQueue.insert(m_replayQueue.end(), events.begin(), events.end());
}

void IOEngine::UpdateInputHint(DeviceKind kind) {
    InputHintMode next = m_activeHint;
    if (kind == DeviceKind::Gamepad) {
        next = InputHintMode::Gamepad;
    } else if (kind == DeviceKind::Keyboard || kind == DeviceKind::Mouse) {
        next = InputHintMode::KeyboardMouse;
    } else {
        next = InputHintMode::ExternalDevice;
    }
    if (next != m_activeHint) {
        m_activeHint = next;
        if (m_onHintChanged) m_onHintChanged(m_activeHint);
    }
}

std::size_t IOEngine::PollAndDrain(std::vector<LogicalActionEvent>& outActions) {
    const std::size_t before = outActions.size();
    std::vector<RawInputPacket> rawBatch;

    for (const auto& dev : m_inputDevices) {
        if (dev) dev->Poll(rawBatch);
    }

    std::vector<LogicalActionEvent> replayBatch;
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        if (!m_externalQueue.empty()) {
            rawBatch.insert(rawBatch.end(),
                            std::make_move_iterator(m_externalQueue.begin()),
                            std::make_move_iterator(m_externalQueue.end()));
            m_externalQueue.clear();
        }
        if (!m_replayQueue.empty()) {
            replayBatch.swap(m_replayQueue);
        }
    }

    for (const auto& pkt : rawBatch) {
        if (auto resolved = m_actionMap.Resolve(pkt)) {
            UpdateInputHint(resolved->kind);
            m_recorder.Record(*resolved);
            outActions.push_back(std::move(*resolved));
        }
    }

    for (auto& rep : replayBatch) {
        UpdateInputHint(rep.kind);
        outActions.push_back(std::move(rep));
    }

    return outActions.size() - before;
}

std::size_t IOEngine::DispatchOutput(const OutputCommand& cmd) {
    std::size_t delivered = 0;
    for (const auto& dev : m_outputDevices) {
        if (!dev) continue;
        const auto desc = dev->Descriptor();
        const bool idMatch   = (cmd.targetDeviceId == 0 || cmd.targetDeviceId == desc.deviceId);
        const bool kindMatch = (cmd.targetKind == desc.kind);
        if (idMatch && kindMatch && dev->SendOutput(cmd)) {
            ++delivered;
        }
    }
    return delivered;
}

} // namespace novaui3::io
