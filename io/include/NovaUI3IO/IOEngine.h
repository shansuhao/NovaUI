#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace novaui3::io {

// ============================================================================
// 1. Device Taxonomy & Packets (Platform-Agnostic, ZERO <Windows.h>)
// ============================================================================
enum class DeviceKind : std::uint8_t {
    Keyboard = 0,
    Mouse,
    Gamepad,
    TouchPen,
    Hid,
    Serial,
    Midi,
    Custom
};

enum class InputHintMode : std::uint8_t {
    KeyboardMouse = 0,
    Gamepad,
    ExternalDevice
};

struct DeviceDescriptor {
    std::uint32_t deviceId{0};
    DeviceKind kind{DeviceKind::Custom};
    std::string name;
    bool connected{true};
};

struct RawInputPacket {
    std::uint32_t deviceId{0};
    DeviceKind kind{DeviceKind::Custom};
    std::uint32_t code{0};        // Key/Button/Axis/HID usage code
    float analogValue{0.0f};      // -1..1 or 0..1 for sticks/triggers/dials/pressure
    bool pressed{false};
    std::uint64_t timestampUs{0};
    std::string rawPayload;       // Optional barcode/serial/MIDI payload
};

struct LogicalActionEvent {
    std::string actionId;         // e.g. "UI.Confirm", "UI.NavUp", "Skill.Q", "Dial.Rotate"
    std::uint32_t deviceId{0};
    DeviceKind kind{DeviceKind::Custom};
    float value{0.0f};
    bool pressed{false};
    std::uint64_t timestampUs{0};
    std::string rawPayload;
};

struct OutputCommand {
    DeviceKind targetKind{DeviceKind::Gamepad};
    std::uint32_t targetDeviceId{0}; // 0 = broadcast to all matching targetKind devices
    std::string channel;             // e.g. "haptic.rumble", "audio.click", "led.status", "serial.tx"
    float intensityLeft{0.0f};       // 0..1 (low-frequency motor / primary channel)
    float intensityRight{0.0f};      // 0..1 (high-frequency motor / secondary channel)
    std::uint32_t durationMs{80};
    std::string payload;
};

// ============================================================================
// 2. Pluggable External Input & Output Device Interfaces
// ============================================================================
class IInputDevice {
public:
    virtual ~IInputDevice() = default;
    [[nodiscard]] virtual DeviceDescriptor Descriptor() const = 0;
    virtual void Poll(std::vector<RawInputPacket>& outPackets) = 0;
};

class IOutputDevice {
public:
    virtual ~IOutputDevice() = default;
    [[nodiscard]] virtual DeviceDescriptor Descriptor() const = 0;
    virtual bool SendOutput(const OutputCommand& cmd) = 0;
};

// ============================================================================
// 3. InputActionMap (Logical Binding + Analog Deadzone Filtering)
// ============================================================================
struct ActionBinding {
    std::string actionId;
    float deadzone{0.15f};
    bool isAnalog{false};
};

class InputActionMap {
public:
    void Bind(DeviceKind kind, std::uint32_t code, std::string actionId, bool isAnalog = false, float deadzone = 0.15f);
    void Unbind(DeviceKind kind, std::uint32_t code);
    void Clear();

    [[nodiscard]] std::optional<LogicalActionEvent> Resolve(const RawInputPacket& packet) const;

private:
    static std::uint64_t MakeKey(DeviceKind kind, std::uint32_t code) noexcept {
        return (static_cast<std::uint64_t>(static_cast<std::uint8_t>(kind)) << 32u) | code;
    }
    std::unordered_map<std::uint64_t, ActionBinding> m_bindings;
};

// ============================================================================
// 4. Deterministic Recording & Replay (CI Automated UI Regression)
// ============================================================================
class InputSessionRecorder {
public:
    void StartRecording() noexcept { m_events.clear(); m_recording = true; }
    void StopRecording() noexcept { m_recording = false; }
    [[nodiscard]] bool IsRecording() const noexcept { return m_recording; }

    void Record(const LogicalActionEvent& ev) {
        if (m_recording) m_events.push_back(ev);
    }

    [[nodiscard]] const std::vector<LogicalActionEvent>& Events() const noexcept { return m_events; }

private:
    bool m_recording{false};
    std::vector<LogicalActionEvent> m_events;
};

// ============================================================================
// 5. IOEngine: Independent Thread-Safe Input/Output Hub
// ============================================================================
class IOEngine {
public:
    using DeviceCallback = std::function<void(const DeviceDescriptor&)>;
    using HintCallback   = std::function<void(InputHintMode)>;

    void RegisterInputDevice(std::shared_ptr<IInputDevice> device);
    void UnregisterInputDevice(std::uint32_t deviceId);

    void RegisterOutputDevice(std::shared_ptr<IOutputDevice> device);
    void UnregisterOutputDevice(std::uint32_t deviceId);

    void SetOnDeviceConnected(DeviceCallback cb) { m_onConnected = std::move(cb); }
    void SetOnDeviceDisconnected(DeviceCallback cb) { m_onDisconnected = std::move(cb); }
    void SetOnInputHintChanged(HintCallback cb) { m_onHintChanged = std::move(cb); }

    [[nodiscard]] InputActionMap& ActionMap() noexcept { return m_actionMap; }
    [[nodiscard]] const InputActionMap& ActionMap() const noexcept { return m_actionMap; }
    [[nodiscard]] InputSessionRecorder& Recorder() noexcept { return m_recorder; }
    [[nodiscard]] InputHintMode ActiveInputHint() const noexcept { return m_activeHint; }

    // Thread-safe push from external HID / Serial / Network / Worker threads
    void PushExternalEvent(RawInputPacket packet);

    // Injects recorded actions for deterministic automated replay
    void EnqueueReplayEvents(const std::vector<LogicalActionEvent>& events);

    // Called once per UI frame: polls devices, drains thread-safe queue, resolves logical actions
    std::size_t PollAndDrain(std::vector<LogicalActionEvent>& outActions);

    // Routes feedback command (rumble / audio cue / LED / serial) to matching IOutputDevice(s)
    std::size_t DispatchOutput(const OutputCommand& cmd);

    [[nodiscard]] std::size_t InputDeviceCount() const noexcept { return m_inputDevices.size(); }
    [[nodiscard]] std::size_t OutputDeviceCount() const noexcept { return m_outputDevices.size(); }

private:
    void UpdateInputHint(DeviceKind kind);

    InputActionMap m_actionMap;
    InputSessionRecorder m_recorder;
    InputHintMode m_activeHint{InputHintMode::KeyboardMouse};

    std::vector<std::shared_ptr<IInputDevice>> m_inputDevices;
    std::vector<std::shared_ptr<IOutputDevice>> m_outputDevices;

    mutable std::mutex m_queueMutex;
    std::vector<RawInputPacket> m_externalQueue;
    std::vector<LogicalActionEvent> m_replayQueue;

    DeviceCallback m_onConnected;
    DeviceCallback m_onDisconnected;
    HintCallback m_onHintChanged;
};

} // namespace novaui3::io
