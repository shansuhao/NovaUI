#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "NovaUI3/AnimationEngine.h"
#include "NovaUI3/Controls.h"
#include "NovaUI3/Diagnostics.h"
#include "NovaUI3/Document.h"
#include "NovaUI3/FocusScope.h"
#include "NovaUI3/ShelfRowAtlas.h"
#include "NovaUI3/VfsAssetManager.h"
#include "NovaUI3BackendD3D12/D3D12BatchBuilder.h"
#include "NovaUI3BackendHeadless/HeadlessBackend.h"
#include "NovaUI3DevTools/InspectorOverlay.h"
#include "NovaUI3IO/IOEngine.h"

using namespace novaui3;

namespace {
class ConsoleLogSink final : public ILogSink {
public:
    void Write(const LogRecord& r) override {
        std::cout << "[" << LogLevelName(r.level) << "] " << r.message << "\n";
    }
    void Flush() override { std::cout.flush(); }
};

class SimulatedHapticGamepad final : public io::IOutputDevice {
public:
    io::DeviceDescriptor Descriptor() const override {
        return io::DeviceDescriptor{100, io::DeviceKind::Gamepad, "Simulated Xbox Controller", true};
    }
    bool SendOutput(const io::OutputCommand& cmd) override {
        std::cout << "[IO::Haptic] Rumble L=" << cmd.intensityLeft
                  << " R=" << cmd.intensityRight
                  << " (" << cmd.durationMs << "ms) channel=" << cmd.channel << "\n";
        return true;
    }
};
} // namespace

int main() {
    // 1. Initialize Diagnostics Engine
    auto& diag = DiagnosticsEngine::Instance();
    diag.Configure(DiagnosticsPolicy::ForProfile(BuildProfile::Beta));
    diag.AddSink(std::make_shared<ConsoleLogSink>());
    NOVAUI_LOG_INFO(ErrorCategory::General, "NovaUI v1.0.0 Game HUD + IOEngine Demo starting...");

    // 2. Setup Independent IOEngine (Gamepad + External HID Dial + Haptic Output)
    io::IOEngine ioEngine;
    auto haptic = std::make_shared<SimulatedHapticGamepad>();
    ioEngine.RegisterOutputDevice(haptic);
    ioEngine.ActionMap().Bind(io::DeviceKind::Gamepad, 0x0008, "UI.NavRight");
    ioEngine.ActionMap().Bind(io::DeviceKind::Gamepad, 0x1000, "Skill.CastQ");

    // Simulate external controller input pushed from hardware polling thread
    ioEngine.PushExternalEvent(io::RawInputPacket{100, io::DeviceKind::Gamepad, 0x0008, 1.0f, true, 1000, {}});
    ioEngine.PushExternalEvent(io::RawInputPacket{100, io::DeviceKind::Gamepad, 0x1000, 1.0f, true, 2000, {}});

    std::vector<io::LogicalActionEvent> actions;
    ioEngine.PollAndDrain(actions);

    // 3. Setup FocusScope (4x6 Inventory Row Navigation)
    FocusScopeManager focus;
    ElementHandle slot0{1, 1}, slot1{2, 1};
    focus.SetBaseScope({
        {slot0, Rect{0, 0, 64, 64}, true},
        {slot1, Rect{72, 0, 64, 64}, true}
    });
    focus.SetFocus(slot0);

    for (const auto& act : actions) {
        if (act.actionId == "UI.NavRight") {
            const auto next = focus.NavigateDirectional(NavDirection::Right);
            std::cout << "[FocusScope] NavRight -> SlotHandle index=" << next.index << "\n";
        } else if (act.actionId == "Skill.CastQ") {
            std::cout << "[GameHUD] Cast Skill Q (Frost Slash) -> Triggering Haptic Feedback\n";
            ioEngine.DispatchOutput(io::OutputCommand{io::DeviceKind::Gamepad, 100, "haptic.skill", 0.65f, 0.35f, 120, {}});
        }
    }

    // 4. Build 200-Node ARPG HUD Snapshot & Coalesce into D3D12 DrawBatches
    FrameRingBuffer ring(3);
    ViewportMetrics vm{};
    vm.logicalWidth = 1920.0f;
    vm.logicalHeight = 1080.0f;
    auto& snap = ring.BeginFrame(0, vm);

    for (int i = 0; i < 24; ++i) {
        SnapshotCmd slotBg{};
        slotBg.kind   = SnapshotCmdKind::RoundedRect;
        slotBg.rect   = Rect{static_cast<float>((i % 6) * 70), static_cast<float>((i / 6) * 70), 64.0f, 64.0f};
        slotBg.radius = 8.0f;
        slotBg.fill   = Color(24, 27, 35, 230);
        snap.Push(slotBg);
    }
    SnapshotCmd hpText{};
    hpText.kind     = SnapshotCmdKind::TextUtf8;
    hpText.rect     = Rect{24, 24, 200, 24};
    hpText.utf8Text = "生命值 780 / 1000";
    snap.Push(hpText);

    d3d12::D3D12BatchBuilder batcher;
    batcher.BuildFromSnapshot(snap);

    ShelfRowAtlas atlas(2048, 2048, 1);
    const auto glyphRegion = atlas.Allocate(24, 24);

    VfsAssetManager vfs;
    const auto fallbackTex = vfs.LoadRgbaOrFallback("vfs://game/missing_icon.png");

    std::cout << "[D3D12BatchBuilder] Instances=" << batcher.Instances().size()
              << ", CoalescedDrawCalls=" << batcher.DrawCallCount() << "\n";
    std::cout << "[ShelfRowAtlas] Allocated=(" << glyphRegion.x << "," << glyphRegion.y
              << ") Epoch=" << glyphRegion.epoch << " VRAM=" << (atlas.VramBytesR8() / (1024u * 1024u)) << "MB\n";
    std::cout << "[VfsAssetManager] Missing asset safely fell back to "
              << fallbackTex.width << "x" << fallbackTex.height << " checkerboard.\n";
    std::cout << "NovaUI v1.0.0 Game HUD + IOEngine Demo completed cleanly!\n";
    return 0;
}
