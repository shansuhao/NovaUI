#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "NovaUI3IO/IOEngine.h"

using namespace novaui3::io;

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                                 \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::cerr << "[FAIL] " << __func__ << ": " << (msg) << "\n"; \
            ++g_failed;                                                  \
            return;                                                      \
        }                                                                \
    } while (0)

#define PASS_TEST()                                                      \
    do {                                                                 \
        ++g_passed;                                                      \
        std::cout << "[PASS] " << __func__ << "\n";                      \
    } while (0)

namespace {
class MockExternalDialDevice final : public IInputDevice, public IOutputDevice {
public:
    DeviceDescriptor Descriptor() const override {
        return DeviceDescriptor{42, DeviceKind::Hid, "StreamDeck Rotary Dial", true};
    }
    void Poll(std::vector<RawInputPacket>& out) override {
        if (pendingPackets.empty()) return;
        out.insert(out.end(), pendingPackets.begin(), pendingPackets.end());
        pendingPackets.clear();
    }
    bool SendOutput(const OutputCommand& cmd) override {
        receivedOutputs.push_back(cmd);
        return true;
    }

    std::vector<RawInputPacket> pendingPackets;
    std::vector<OutputCommand> receivedOutputs;
};
} // namespace

// 1. Hot-plug lifecycle + Analog deadzone filtering + InputHint auto-switch
static void Test_IOEngine_HotPlug_Deadzone_And_HintSwitch() {
    IOEngine io;
    int connected = 0, disconnected = 0;
    InputHintMode lastHint = InputHintMode::KeyboardMouse;

    io.SetOnDeviceConnected([&](const DeviceDescriptor&) { ++connected; });
    io.SetOnDeviceDisconnected([&](const DeviceDescriptor&) { ++disconnected; });
    io.SetOnInputHintChanged([&](InputHintMode m) { lastHint = m; });

    auto dial = std::make_shared<MockExternalDialDevice>();
    io.RegisterInputDevice(dial);
    io.RegisterOutputDevice(dial);
    CHECK(connected == 2 && io.InputDeviceCount() == 1 && io.OutputDeviceCount() == 1, "hot-plug connect");

    io.ActionMap().Bind(DeviceKind::Gamepad, 0x10001, "UI.StickX", true, 0.20f);
    io.ActionMap().Bind(DeviceKind::Hid, 7, "Dial.Rotate", true, 0.10f);

    // Below deadzone (0.12 < 0.20) must be filtered out!
    io.PushExternalEvent(RawInputPacket{100, DeviceKind::Gamepad, 0x10001, 0.12f, true, 1, {}});
    // Above deadzone (0.60 >= 0.20) must resolve to (0.60 - 0.20) / 0.80 = 0.50!
    io.PushExternalEvent(RawInputPacket{100, DeviceKind::Gamepad, 0x10001, 0.60f, true, 2, {}});

    std::vector<LogicalActionEvent> actions;
    io.PollAndDrain(actions);
    CHECK(actions.size() == 1 && actions[0].actionId == "UI.StickX", "deadzone filtering");
    CHECK(std::fabs(actions[0].value - 0.50f) < 0.01f, "rescaled analog value");
    CHECK(lastHint == InputHintMode::Gamepad, "InputHint auto-switched to Gamepad");

    // External HID dial switches hint to ExternalDevice & delivers OutputCommand back to HID!
    dial->pendingPackets.push_back(RawInputPacket{42, DeviceKind::Hid, 7, 0.55f, true, 3, "CW"});
    actions.clear();
    io.PollAndDrain(actions);
    CHECK(actions.size() == 1 && actions[0].rawPayload == "CW", "external HID packet received");
    CHECK(lastHint == InputHintMode::ExternalDevice, "InputHint switched to ExternalDevice");

    const std::size_t sent = io.DispatchOutput(OutputCommand{DeviceKind::Hid, 42, "led.ring", 1.0f, 0.0f, 120, "#3B82F6"});
    CHECK(sent == 1 && dial->receivedOutputs.size() == 1 && dial->receivedOutputs[0].payload == "#3B82F6",
          "external output feedback delivered");

    io.UnregisterInputDevice(42);
    CHECK(disconnected == 1 && io.InputDeviceCount() == 0, "hot-plug disconnect");
    PASS_TEST();
}

// 2. Cross-thread worker push + deterministic Recording & Replay
static void Test_IOEngine_CrossThreadPush_And_RecordReplay() {
    IOEngine io;
    io.ActionMap().Bind(DeviceKind::Serial, 1, "Barcode.Scan", false, 0.0f);
    io.Recorder().StartRecording();

    std::thread worker([&]() {
        for (int i = 0; i < 5; ++i) {
            io.PushExternalEvent(RawInputPacket{77, DeviceKind::Serial, 1, 1.0f, true,
                                                static_cast<std::uint64_t>(i), "SKU-" + std::to_string(i)});
        }
    });
    worker.join();

    std::vector<LogicalActionEvent> live;
    io.PollAndDrain(live);
    io.Recorder().StopRecording();
    CHECK(live.size() == 5 && io.Recorder().Events().size() == 5, "all 5 cross-thread serial events captured & recorded");

    // Replay into a fresh frame deterministically
    io.EnqueueReplayEvents(io.Recorder().Events());
    std::vector<LogicalActionEvent> replayed;
    io.PollAndDrain(replayed);
    CHECK(replayed.size() == 5 && replayed[4].rawPayload == "SKU-4", "deterministic replay matches recording");
    PASS_TEST();
}

int main() {
    Test_IOEngine_HotPlug_Deadzone_And_HintSwitch();
    Test_IOEngine_CrossThreadPush_And_RecordReplay();

    std::cout << "\nNovaUI IOEngine Tests: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
