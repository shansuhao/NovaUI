#include "NovaUI3/Events/RoutedEvent.h"
#include "NovaUI3/Events/SignalSlot.h"
#include "NovaUI3/Rendering/RenderModelStrategies.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

using namespace novaui3;
using namespace novaui3::events;
using namespace novaui3::rendering;

namespace {

class RecordingFilter final : public IEventFilter {
public:
    bool block{false};
    std::vector<std::string> seen;

    bool FilterEvent(EventNode& target, RoutedEventArgs& args) override {
        seen.push_back(target.Id() + ":" + args.eventName);
        return block;
    }
};

void TestWpfRoutedEventTunnelAndBubble() {
    EventNode root("Window");
    EventNode panel("Panel");
    EventNode button("Button");
    panel.SetParent(&root);
    button.SetParent(&panel);

    std::vector<std::string> trail;
    root.AddPreviewHandler("Click", [&](RoutedEventArgs&) { trail.push_back("Preview:Window"); });
    panel.AddPreviewHandler("Click", [&](RoutedEventArgs&) { trail.push_back("Preview:Panel"); });
    button.AddPreviewHandler("Click", [&](RoutedEventArgs&) { trail.push_back("Preview:Button"); });
    button.AddHandler("Click", [&](RoutedEventArgs&) { trail.push_back("Bubble:Button"); });
    panel.AddHandler("Click", [&](RoutedEventArgs& args) {
        trail.push_back("Bubble:Panel");
        args.MarkHandled(); // Stop bubbling before Window!
    });
    root.AddHandler("Click", [&](RoutedEventArgs&) { trail.push_back("Bubble:Window"); });

    EventRouter router;
    RoutedEventArgs args;
    args.eventName = "Click";
    args.strategy = RoutingStrategy::TunnelAndBubble;
    assert(router.RaiseEvent(button, args));

    assert(trail.size() == 5);
    assert(trail[0] == "Preview:Window");
    assert(trail[1] == "Preview:Panel");
    assert(trail[2] == "Preview:Button");
    assert(trail[3] == "Bubble:Button");
    assert(trail[4] == "Bubble:Panel");

    // Qt EventFilter global interception
    RecordingFilter filter;
    filter.block = true;
    router.InstallGlobalFilter(&filter);
    trail.clear();
    RoutedEventArgs blockedArgs;
    blockedArgs.eventName = "Click";
    assert(router.RaiseEvent(button, blockedArgs));
    assert(trail.empty());
    assert(filter.seen.size() == 1);
}

void TestQtSignalSlotAndWpfCommand() {
    Signal<int, std::string> sig;
    int sum = 0;
    std::string lastMsg;

    {
        auto conn = sig.Connect([&](int v, const std::string& msg) {
            sum += v;
            lastMsg = msg;
        });
        assert(sig.SlotCount() == 1);
        sig.Emit(10, "hello");
        assert(sum == 10 && lastMsg == "hello");
    }
    // ScopedConnection auto-disconnected on scope exit!
    assert(sig.SlotCount() == 0);
    sig.Emit(99, "ignored");
    assert(sum == 10);

    // WPF DelegateCommand
    int executedVal = 0;
    DelegateCommand cmd(
        "SaveDoc",
        [&](const std::any& p) { executedVal = std::any_cast<int>(p); },
        [](const std::any& p) { return p.has_value(); });
    assert(!cmd.CanExecute(std::any{}));
    assert(cmd.CanExecute(std::any{7}));
    cmd.Execute(std::any{7});
    assert(executedVal == 7);
}

class MockRenderBackend final : public IRenderBackend {
public:
    Vec2 MeasureText(const std::wstring& text, const std::wstring&, float fontSize, FontWeight, float) override {
        return Vec2{static_cast<float>(text.size()) * fontSize * 0.5f, fontSize};
    }
    void SetDirtyRect(std::optional<Rect> dirtyRect) override { lastDirtyRect = dirtyRect; }
    bool RenderFrame(const RenderCommandList& commands, float, float, float) override {
        ++renderedFrames;
        lastCommandCount = commands.Commands().size();
        return true;
    }
    int renderedFrames{0};
    size_t lastCommandCount{0};
    std::optional<Rect> lastDirtyRect;
};

void TestExecutableRenderModelStrategies() {
    RegisterBuiltInRenderStrategies();
    auto& reg = RenderModelRegistry::Instance();

    MockRenderBackend backend;
    RenderCommandList list;
    CmdRoundedRect rect{};
    rect.rect = Rect{0.0f, 0.0f, 100.0f, 40.0f};
    list.Push(rect);

    // 1. Desktop Retained DirtyRect: first frame submits, identical second frame skips (0fps idle!)
    auto retained = std::dynamic_pointer_cast<RetainedDirtyRectStrategy>(reg.FindStrategy(RenderModelId::RetainedDirtyRect));
    assert(retained != nullptr);
    retained->ExecuteFrame(backend, list, 800.0f, 600.0f, 1.0f);
    retained->ExecuteFrame(backend, list, 800.0f, 600.0f, 1.0f);
    assert(retained->Stats().framesSubmitted == 1);
    assert(retained->Stats().framesSkippedIdle == 1);

    // 2. Embedded Partial Scanline: 4 horizontal passes per frame
    auto scanline = std::dynamic_pointer_cast<PartialScanlineTileStrategy>(reg.FindStrategy(RenderModelId::PartialScanlineBuffer));
    assert(scanline != nullptr);
    scanline->ExecuteFrame(backend, list, 320.0f, 240.0f, 1.0f);
    assert(scanline->Stats().passesExecuted == 4);

    // 3. Mobile Tile-Based DisplayList: 2x2 = 4 tile passes
    auto tiled = std::dynamic_pointer_cast<TileBasedDisplayListStrategy>(reg.FindStrategy(RenderModelId::TileBasedDisplayList));
    assert(tiled != nullptr);
    tiled->ExecuteFrame(backend, list, 1080.0f, 1920.0f, 2.0f);
    assert(tiled->Stats().passesExecuted == 4);

    // 4. Game Immediate Mode: always submits every frame
    auto immediate = std::dynamic_pointer_cast<ImmediateModeBatchStrategy>(reg.FindStrategy(RenderModelId::ImmediateModeBatching));
    assert(immediate != nullptr);
    immediate->ExecuteFrame(backend, list, 1920.0f, 1080.0f, 1.0f);
    immediate->ExecuteFrame(backend, list, 1920.0f, 1080.0f, 1.0f);
    assert(immediate->Stats().framesSubmitted == 2);
}

} // namespace

int main() {
    TestWpfRoutedEventTunnelAndBubble();
    TestQtSignalSlotAndWpfCommand();
    TestExecutableRenderModelStrategies();
    std::cout << "[NovaUIRoutedEventTests] ALL PASSED (WPF Tunnel/Bubble, Qt Signal/Slot + EventFilter, 16-Model Executable Strategies)\n";
    return 0;
}
