#include <atomic>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <vector>

#include "NovaUI3/AnimationEngine.h"
#include "NovaUI3/Document.h"
#include "NovaUI3/FrameArena.h"
#include "NovaUI3/Primitives.h"
#include "NovaUI3/Reactive.h"
#include "NovaUI3BackendD3D12/D3D12BackendStub.h"
#include "NovaUI3BackendHeadless/HeadlessBackend.h"
#include "NovaUI3DevTools/InspectorOverlay.h"

using namespace novaui3;

// ============================================================================
// Global Allocation Counter (Verifies CI Hot-Path allocCount == 0 Gate!)
// ============================================================================
namespace {
std::atomic<bool> g_trackAllocs{false};
std::atomic<std::size_t> g_allocCount{0};
} // namespace

void* operator new(std::size_t size) {
    if (g_trackAllocs.load(std::memory_order_relaxed)) {
        g_allocCount.fetch_add(1, std::memory_order_relaxed);
    }
    if (void* ptr = std::malloc(size == 0 ? 1 : size)) return ptr;
    throw std::bad_alloc();
}

void operator delete(void* ptr) noexcept {
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t) noexcept {
    std::free(ptr);
}

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                                           \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::cerr << "[FAIL] " << __func__ << ": " << (msg) << "\n";           \
            ++g_failed;                                                            \
            return;                                                                \
        }                                                                          \
    } while (0)

#define PASS_TEST()                                                                \
    do {                                                                           \
        ++g_passed;                                                                \
        std::cout << "[PASS] " << __func__ << "\n";                                \
    } while (0)

// 1. ElementHandle generational anti-UAF verification
static void Test_ElementHandle_AntiUAF_And_GenerationBump() {
    ElementHandleRegistry reg;
    int dummyA = 1;
    int dummyB = 2;
    auto* ptrA = reinterpret_cast<UIElement*>(&dummyA);
    auto* ptrB = reinterpret_cast<UIElement*>(&dummyB);

    ElementHandle h1 = reg.Register(ptrA);
    CHECK(h1.Valid(), "h1 must be valid");
    CHECK(reg.IsAlive(h1) && reg.Resolve(h1) == ptrA, "h1 must resolve to ptrA");
    CHECK(reg.ActiveCount() == 1, "ActiveCount must be 1");

    reg.Unregister(h1);
    CHECK(!reg.IsAlive(h1) && reg.Resolve(h1) == nullptr, "h1 must be dead after unregister");

    ElementHandle h2 = reg.Register(ptrB);
    CHECK(h2.index == h1.index, "slot should be reused");
    CHECK(h2.generation != h1.generation, "generation must bump on reuse");
    CHECK(!reg.IsAlive(h1), "stale handle h1 must stay dead even after slot reuse");
    CHECK(reg.IsAlive(h2) && reg.Resolve(h2) == ptrB, "h2 must resolve to ptrB");
    PASS_TEST();
}

// 2. DirtyFlags bitmask & ViewportMetrics derived physical dimensions
static void Test_DirtyFlags_And_ViewportMetrics() {
    DirtyFlags flags = DirtyFlags::None;
    CHECK(!HasDirty(flags, DirtyFlags::Layout), "initially clean");
    flags |= DirtyFlags::Paint;
    CHECK(HasDirty(flags, DirtyFlags::Paint) && !HasDirty(flags, DirtyFlags::Layout), "paint-only flag");
    flags |= DirtyFlags::Volatile;
    CHECK(HasDirty(flags, DirtyFlags::Volatile), "volatile flag");

    ViewportMetrics vm{};
    vm.logicalWidth = 1280.0f;
    vm.logicalHeight = 720.0f;
    vm.dpiScale = 1.5f;
    CHECK(vm.PhysicalWidth() == 1920u && vm.PhysicalHeight() == 1080u, "derived physical size must match 1.5x DPI");

    EventReply rep = EventReply::Handled(true, true);
    CHECK(rep.consumed && rep.needsRedraw && rep.capturePointer, "EventReply contract");
    PASS_TEST();
}

// 3. ChunkedArena steady-state 0-malloc & self-contained UTF-8 RenderSnapshot
static void Test_ChunkedArena_ZeroSteadyStateMalloc_And_SelfContainedSnapshot() {
    FrameRingBuffer ring(3, 64u * 1024u);
    HeadlessSnapshotConsumer consumer;
    ViewportMetrics vm{};

    // Warm up all 3 ring slots (frame 0, 1, 2)
    std::string mutableText = "NovaUI v0.6.0 中文自包含快照测试";
    for (std::uint64_t f = 0; f < 3; ++f) {
        auto& snap = ring.BeginFrame(f, vm);
        for (int i = 0; i < 60; ++i) {
            SnapshotCmd cmd{};
            cmd.kind = (i % 2 == 0) ? SnapshotCmdKind::RoundedRect : SnapshotCmdKind::TextUtf8;
            cmd.rect = Rect{static_cast<float>(i * 10), 0.0f, 80.0f, 24.0f};
            if (cmd.kind == SnapshotCmdKind::TextUtf8) cmd.utf8Text = mutableText;
            snap.Push(cmd);
        }
        auto stats = consumer.Consume(snap);
        CHECK(stats.commandCount == 60, "warm-up command count");
    }

    // Mutate source string after snapshot capture -> verify Arena copy stays intact (zero UAF)
    auto& checkSnap = ring.BeginFrame(3, vm);
    SnapshotCmd textCmd{};
    textCmd.kind = SnapshotCmdKind::TextUtf8;
    textCmd.utf8Text = mutableText;
    checkSnap.Push(textCmd);
    mutableText = "MUTATED_OVERWRITTEN_SOURCE";
    std::string capturedCopy;
    checkSnap.ForEach([&](const SnapshotCmd& c) { capturedCopy = std::string(c.utf8Text); });
    CHECK(capturedCopy == "NovaUI v0.6.0 中文自包含快照测试", "RenderSnapshot UTF-8 slice must be independent of source");

    // Steady-state 100-frame zero heap allocation gate (allocCount == 0)!
    g_allocCount.store(0, std::memory_order_relaxed);
    g_trackAllocs.store(true, std::memory_order_relaxed);
    for (std::uint64_t f = 4; f < 104; ++f) {
        auto& snap = ring.BeginFrame(f, vm);
        for (int i = 0; i < 60; ++i) {
            SnapshotCmd cmd{};
            cmd.kind = (i % 2 == 0) ? SnapshotCmdKind::RoundedRect : SnapshotCmdKind::TextUtf8;
            cmd.rect = Rect{static_cast<float>(i * 10), 0.0f, 80.0f, 24.0f};
            if (cmd.kind == SnapshotCmdKind::TextUtf8) cmd.utf8Text = "HP 780 / 1000";
            snap.Push(cmd);
        }
        (void)consumer.Consume(snap);
    }
    g_trackAllocs.store(false, std::memory_order_relaxed);

    const std::size_t hotAllocs = g_allocCount.load(std::memory_order_relaxed);
    CHECK(hotAllocs == 0, "Steady-state 100-frame hot path MUST perform 0 heap allocations!");
    PASS_TEST();
}

// 4. DeferredReleaseQueue GPU Fence Safety (GameMultiThread)
static void Test_FrameRingBuffer_DeferredReleaseQueue_GpuFenceSafety() {
    FrameRingBuffer ring(3);
    std::vector<std::uint64_t> destroyedTextIds;
    std::vector<std::uint64_t> destroyedTexIds;

    ring.ReleaseQueue().SetDestroyCallbacks(
        [&](TextLayoutHandle h) { destroyedTextIds.push_back(h.id); },
        [&](TextureHandle h) { destroyedTexIds.push_back(h.id); });

    ring.ReleaseQueue().EnqueueTextLayout(10, TextLayoutHandle{101});
    ring.ReleaseQueue().EnqueueTexture(12, TextureHandle{202});
    CHECK(ring.ReleaseQueue().PendingCount() == 2, "2 resources queued");

    // GPU completed frame 9 -> nothing should be destroyed yet!
    CHECK(ring.NotifyGpuFenceCompleted(9) == 0, "frame 9 must not destroy frame 10/12 resources");
    CHECK(destroyedTextIds.empty() && destroyedTexIds.empty(), "zero premature destruction");

    // GPU completed frame 10 -> only TextLayout 101 destroyed
    CHECK(ring.NotifyGpuFenceCompleted(10) == 1, "frame 10 destroys text 101");
    CHECK(destroyedTextIds.size() == 1 && destroyedTextIds[0] == 101, "text 101 destroyed");
    CHECK(destroyedTexIds.empty(), "texture 202 still in-flight");

    // GPU completed frame 12 -> Texture 202 destroyed
    CHECK(ring.NotifyGpuFenceCompleted(12) == 1, "frame 12 destroys texture 202");
    CHECK(destroyedTexIds.size() == 1 && destroyedTexIds[0] == 202, "texture 202 destroyed");
    CHECK(ring.ReleaseQueue().PendingCount() == 0, "queue drained");
    PASS_TEST();
}

// 5. Computed<T> auto dependency tracking & deduplication
static void Test_Computed_AutoDependencyTracking_And_Deduplication() {
    Observable<int> baseAtk(100);
    Observable<int> bonusAtk(20);
    Computed<int> totalAtk([&]() { return baseAtk.Get() + bonusAtk.Get(); });

    CHECK(totalAtk.Get() == 120, "initial computed value must be 120");

    int notifyCount = 0;
    int lastNotified = 0;
    {
        auto sub = totalAtk.Subscribe([&](const int& v) {
            ++notifyCount;
            lastNotified = v;
        });
        baseAtk.Set(150);
        CHECK(notifyCount == 1 && lastNotified == 170, "updating baseAtk must notify Computed");

        bonusAtk.Set(20); // no-op change
        CHECK(notifyCount == 1, "unchanged value must not trigger duplicate notify");

        bonusAtk.Set(40);
        CHECK(notifyCount == 2 && lastNotified == 190, "updating bonusAtk must notify Computed");
    }
    CHECK(totalAtk.ObserverCount() == 0, "RAII subscription must auto-unsubscribe");
    PASS_TEST();
}

// 6. ObservableList incremental change events & re-entrancy safety
static void Test_ObservableList_IncrementalChanges_And_ReentrancySafety() {
    ObservableList<std::string> list;
    std::vector<ListChangeKind> events;
    Subscription selfSub;

    selfSub = list.Subscribe([&](const ListChange& ch) {
        events.push_back(ch.kind);
        // Re-entrant unsubscribe during callback must NOT crash!
        if (ch.kind == ListChangeKind::Move) {
            selfSub.Reset();
        }
    });

    list.PushBack("Sword");
    list.PushBack("Potion");
    list.Move(0, 1);
    list.RemoveAt(0); // selfSub already unsubscribed during Move

    CHECK(list.Size() == 1 && list.Items()[0] == "Sword", "list state after Move + RemoveAt");
    CHECK(events.size() == 3 && events[0] == ListChangeKind::Insert && events[2] == ListChangeKind::Move,
          "re-entrant unsubscribe must work safely");
    PASS_TEST();
}

// 7. AnimationEngine 4-substep spring & Retarget velocity preservation
static void Test_AnimationEngine_SpringRetarget_VelocityContinuity() {
    ElementHandleRegistry reg;
    int dummy = 0;
    ElementHandle h = reg.Register(reinterpret_cast<UIElement*>(&dummy));
    AnimationEngine engine(&reg);

    float latestVal = 0.0f;
    engine.StartSpring(h, AnimProperty::Height, 38.0f, 140.0f, SpringConfig{380.0f, 26.0f, 1.0f, 0.01f},
                       ConflictPolicy::Retarget, TimeChannel::UI_Unscaled,
                       TrackDelegates{nullptr, [&](float v, AnimDirtyClass) { latestVal = v; }, nullptr, nullptr});

    // Advance 4 frames so velocity is strongly positive
    for (int i = 0; i < 4; ++i) engine.Tick(0.016f);
    const float velBeforeInterrupt = engine.QueryVelocity(h, AnimProperty::Height);
    const float valBeforeInterrupt = latestVal;
    CHECK(velBeforeInterrupt > 50.0f, "spring must have positive velocity mid-flight");

    // Interrupt with Retarget back to 38.0f -> must preserve live velocity with zero jump!
    engine.StartSpring(h, AnimProperty::Height, 140.0f, 38.0f, SpringConfig{380.0f, 26.0f, 1.0f, 0.01f},
                       ConflictPolicy::Retarget);
    const float velRightAfterRetarget = engine.QueryVelocity(h, AnimProperty::Height);
    CHECK(std::fabs(velRightAfterRetarget - velBeforeInterrupt) < 1e-3f, "Retarget must preserve live velocity");

    // Next tick should be smooth (no teleportation)
    engine.Tick(0.016f);
    CHECK(std::fabs(latestVal - valBeforeInterrupt) < 30.0f, "no sudden jump on Retarget");
    PASS_TEST();
}

// 8. AnimationEngine PaintOnly vs LayoutAffecting dirty split & 0fps idle sleep
static void Test_AnimationEngine_PaintOnlySplit_And_0fpsIdleSleep() {
    AnimationEngine engine;
    ElementHandle h{1, 1};

    bool completed = false;
    engine.StartSpring(h, AnimProperty::Opacity, 0.0f, 1.0f, SpringConfig{500.0f, 35.0f, 1.0f, 0.01f},
                       ConflictPolicy::Replace, TimeChannel::UI_Unscaled,
                       TrackDelegates{nullptr, nullptr, [&]() { completed = true; }, nullptr});

    auto firstTick = engine.Tick(0.016f);
    CHECK(firstTick.hasActiveTracks, "active while animating");
    CHECK(firstTick.paintOnlyUpdates == 1 && firstTick.layoutAffectingUpdates == 0,
          "Opacity MUST route to PaintOnly (0 Yoga relayouts)");

    for (int i = 0; i < 120 && !engine.IsIdle(); ++i) {
        engine.Tick(0.016f);
    }
    CHECK(completed && engine.IsIdle(), "engine must settle and return to 0fps idle sleep");
    auto idleTick = engine.Tick(0.016f);
    CHECK(!idleTick.hasActiveTracks, "idle tick must signal 0fps sleep");
    PASS_TEST();
}

// 9. AnimationEngine Dead ElementHandle auto-cancel, dt clamp & ReducedMotion
static void Test_AnimationEngine_DeadHandle_DtClamp_ReducedMotion() {
    ElementHandleRegistry reg;
    int dummy = 0;
    ElementHandle h = reg.Register(reinterpret_cast<UIElement*>(&dummy));
    AnimationEngine engine(&reg);

    bool cancelled = false;
    engine.StartSpring(h, AnimProperty::Scale, 0.9f, 1.0f, {}, ConflictPolicy::Replace,
                       TimeChannel::UI_Unscaled,
                       TrackDelegates{nullptr, nullptr, nullptr, [&]() { cancelled = true; }});

    // Destroy target element -> next Tick must auto-cancel without UAF!
    reg.Unregister(h);
    engine.Tick(0.016f);
    CHECK(cancelled && engine.IsIdle(), "dead ElementHandle must auto-cancel");

    // Test dt clamp (12.0s debugger spike clamped to 0.05s) + ReducedMotion fast-complete
    ElementHandle h2 = reg.Register(reinterpret_cast<UIElement*>(&dummy));
    engine.Clock().reducedMotion = true;
    float finalVal = 0.0f;
    engine.StartSpring(h2, AnimProperty::Opacity, 0.0f, 1.0f, {}, ConflictPolicy::Replace,
                       TimeChannel::UI_Unscaled,
                       TrackDelegates{nullptr, [&](float v, AnimDirtyClass) { finalVal = v; }, nullptr, nullptr});
    engine.Tick(12.0f); // clamped to 0.05s
    engine.Tick(12.0f); // +0.05s = 0.10s >= 0.08s -> completed cleanly
    CHECK(engine.IsIdle() && std::fabs(finalVal - 1.0f) < 1e-3f, "ReducedMotion + dt clamp must settle cleanly");
    PASS_TEST();
}

// 10. HeadlessTextEngine UTF-8 & DevTools dormant zero-overhead verification
static void Test_HeadlessBackend_And_DevToolsDormantZeroCost() {
    HeadlessTextEngine textEngine;
    TextStyleDesc style{};
    style.fontSize = 14.0f;
    auto handle = textEngine.CreateOrCacheLayout("NovaUI 架构", style, 400.0f, 40.0f);
    CHECK(handle.Valid() && textEngine.CachedLayoutCount() == 1, "layout cached");
    CHECK(textEngine.GetCaretRect(handle, 6).x > 0.0f, "caret rect valid");
    textEngine.ReleaseLayout(handle);
    CHECK(textEngine.CachedLayoutCount() == 0, "layout released");

    // Verify DevTools InspectorOverlay emits 0 commands when dormant (IsOpen() == false)
    FrameRingBuffer ring(1);
    auto& snap = ring.BeginFrame(0, ViewportMetrics{});
    InspectorOverlay inspector;
    inspector.SelectElement(ElementHandle{1, 1});
    inspector.EmitOverlayCommands(snap, Rect{10, 10, 100, 40});
    CHECK(snap.Empty(), "dormant F12 inspector MUST emit 0 commands");

    inspector.Toggle();
    inspector.EmitOverlayCommands(snap, Rect{10, 10, 100, 40});
    CHECK(snap.CommandCount() == 1, "open F12 inspector emits highlight command");
    PASS_TEST();
}

// 11. Unified UIDocument: ElementHandle lifecycle + EventReply + BuildSnapshot + Malformed XML ExceptionBoundary
static void Test_UnifiedDocument_Handle_EventReply_And_RenderSnapshot() {
    UIDocument doc;
    CHECK(!doc.LoadViewFromString("<UnclosedTag>"), "malformed XML must fail safely via ExceptionBoundary");

    CHECK(doc.LoadStyleSheetFromString(".card { width: 200px; height: 48px; background: #1E2028; }"), "load nss");
    CHECK(doc.LoadViewFromString(R"(<Box Id="root" Class="card" Interactive="true"><Text Id="t1" Text="NovaUI 统一重构" /></Box>)"), "load nxml");

    auto root = doc.Root();
    auto txt  = root->FindById("t1");
    CHECK(root && txt && root->handle.Valid() && txt->handle.Valid(), "all mounted elements must hold valid ElementHandle");
    CHECK(doc.HandleRegistry().ActiveCount() == 2, "2 active handles registered");

    EventReply moveReply = doc.DispatchMouseMove(10.0f, 10.0f);
    CHECK(moveReply.consumed || !moveReply.capturePointer, "EventReply returned cleanly");

    auto& snap = doc.BuildSnapshot(0, ViewportMetrics{});
    HeadlessSnapshotConsumer consumer;
    auto stats = consumer.Consume(snap);
    CHECK(stats.commandCount >= 2 && stats.textCommandCount == 1 && stats.totalUtf8Bytes > 0,
          "UIDocument::BuildSnapshot must emit self-contained UTF-8 snapshot");

    // Unmount root -> ElementHandles must auto-unregister (zero UAF!)
    ElementHandle oldTxtHandle = txt->handle;
    txt.reset();
    root.reset();
    CHECK(doc.LoadViewFromString(R"(<Box Id="empty" />)"), "replace root");
    CHECK(!doc.HandleRegistry().IsAlive(oldTxtHandle), "unmounted element handle must be dead");
    PASS_TEST();
}

int main() {
    Test_ElementHandle_AntiUAF_And_GenerationBump();
    Test_DirtyFlags_And_ViewportMetrics();
    Test_ChunkedArena_ZeroSteadyStateMalloc_And_SelfContainedSnapshot();
    Test_FrameRingBuffer_DeferredReleaseQueue_GpuFenceSafety();
    Test_Computed_AutoDependencyTracking_And_Deduplication();
    Test_ObservableList_IncrementalChanges_And_ReentrancySafety();
    Test_AnimationEngine_SpringRetarget_VelocityContinuity();
    Test_AnimationEngine_PaintOnlySplit_And_0fpsIdleSleep();
    Test_AnimationEngine_DeadHandle_DtClamp_ReducedMotion();
    Test_HeadlessBackend_And_DevToolsDormantZeroCost();
    Test_UnifiedDocument_Handle_EventReply_And_RenderSnapshot();

    std::cout << "\nNovaUI v0.6.0 Tests: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
