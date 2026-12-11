#include <cmath>
#include <iostream>
#include <string>
#include "NovaUI3/Document.h"
#include "NovaUI3/HitTestGrid.h"
#include "NovaUI3/InputPipeline.h"
#include "NovaUI3/PlatformServices.h"
#include "NovaUI3/PopupLayout.h"

using namespace novaui3;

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

// 1. HitTestGrid Fix #1 & #2: ScrollOffset O(1) update & strict ClipRect rejection
static void Test_HitTestGrid_ScrollOffset_And_ClipRect_Rejection() {
    HitTestGrid grid;
    grid.Reset(1280.0f, 720.0f);

    // ScrollView viewport is [100, 100, 240, 200] (y: 100..300)
    const Rect scrollViewport{100.0f, 100.0f, 240.0f, 200.0f};
    HitTestEntry rowA{};
    rowA.handle = ElementHandle{10, 1};
    rowA.scrollContainerId = 1;
    rowA.logicalBounds = Rect{100.0f, 100.0f, 240.0f, 40.0f};
    rowA.clippedScreenBounds = scrollViewport;
    rowA.zOrder = 10;
    grid.Register(rowA);

    HitTestEntry rowB{};
    rowB.handle = ElementHandle{11, 1};
    rowB.scrollContainerId = 1;
    rowB.logicalBounds = Rect{100.0f, 320.0f, 240.0f, 40.0f}; // Initially below viewport!
    rowB.clippedScreenBounds = scrollViewport;
    rowB.zOrder = 10;
    grid.Register(rowB);

    // Before scrolling: (150, 120) hits rowA; (150, 330) is outside ClipRect -> MUST NOT hit rowB!
    CHECK(grid.Query(150.0f, 120.0f) == rowA.handle, "unscrolled hit rowA");
    CHECK(!grid.Query(150.0f, 330.0f).Valid(), "clipped rowB outside ScrollView MUST NOT be hit");

    // Scroll down by 220px without rebuilding grid -> rowB moves into y=100..140!
    grid.SetScrollOffset(1, 220.0f);
    CHECK(grid.Query(150.0f, 120.0f) == rowB.handle, "after O(1) scroll offset, (150,120) must hit rowB");
    PASS_TEST();
}

// 2. HitTestGrid Fix #3 & #4: >25% LargeOverlay separation & DynamicHit inverse transform
static void Test_HitTestGrid_LargeOverlay_And_DynamicTransformHit() {
    HitTestGrid grid;
    grid.Reset(1000.0f, 800.0f);

    // Fullscreen modal backdrop (>25% viewport) -> routed to LargeOverlay list
    HitTestEntry backdrop{};
    backdrop.handle = ElementHandle{1, 1};
    backdrop.logicalBounds = Rect{0, 0, 1000.0f, 800.0f};
    backdrop.clippedScreenBounds = Rect{0, 0, 1000.0f, 800.0f};
    backdrop.zOrder = 1;
    grid.Register(backdrop);
    CHECK(grid.LargeOverlayCount() == 1, ">25% overlay must bypass grid into linear list");

    // Animated button translated +100px right and scaled 2.0x
    HitTestEntry animBtn{};
    animBtn.handle = ElementHandle{2, 1};
    animBtn.logicalBounds = Rect{100.0f, 100.0f, 100.0f, 40.0f}; // center (150,120)
    animBtn.clippedScreenBounds = Rect{0, 0, 1000.0f, 800.0f};
    animBtn.zOrder = 10;
    animBtn.dynamicHit = true;
    animBtn.translate = Vec2{100.0f, 0.0f}; // visual center now (250, 120), width 200 (150..350)
    animBtn.scale = 2.0f;
    grid.Register(animBtn);
    CHECK(grid.DynamicEntryCount() == 1, "DynamicHit registered");

    // Clicking visual translated edge (330, 120) must hit animBtn via inverse transform!
    CHECK(grid.Query(330.0f, 120.0f) == animBtn.handle, "DynamicHit inverse transform must hit animated bounds");
    // Clicking far away hits backdrop
    CHECK(grid.Query(800.0f, 600.0f) == backdrop.handle, "backdrop hit outside button");
    PASS_TEST();
}

// 3. GestureDragController: 4px threshold + Esc/Blur Cancel
static void Test_GestureDrag_4pxThreshold_And_EscBlurCancel() {
    GestureDragController drag(4.0f);
    EventReply reply{};
    ElementHandle item{5, 1};

    // Short move (<4px) -> ClickTriggered
    (void)drag.OnPointerDown(item, Vec2{100.0f, 100.0f});
    CHECK(drag.OnPointerMove(Vec2{102.0f, 101.0f}, reply) == DragOutcome::None, "<4px must not start drag");
    CHECK(!reply.capturePointer, "no capture below 4px");
    CHECK(drag.OnPointerUp(Vec2{102.0f, 101.0f}, true, reply) == DragOutcome::ClickTriggered, "<4px release = Click");

    // Long move (>=4px) -> DragStarted (captures pointer) -> Esc Cancel
    (void)drag.OnPointerDown(item, Vec2{100.0f, 100.0f});
    CHECK(drag.OnPointerMove(Vec2{105.0f, 100.0f}, reply) == DragOutcome::DragStarted, ">=4px starts drag");
    CHECK(reply.capturePointer, "dragging must request pointer capture");
    CHECK(drag.Cancel(reply) == DragOutcome::DragCancelled, "Esc/Alt+Tab cancels drag cleanly");
    CHECK(drag.Phase() == DragPhase::Idle && !reply.capturePointer, "cancel resets to Idle and releases capture");
    PASS_TEST();
}

// 4. HoverIntentTracker: 160ms confirmation & 380ms leave debounce
static void Test_HoverIntent_160msConfirm_And_380msLeaveDebounce() {
    HoverIntentTracker tracker(0.160f, 0.380f);

    // Quick sweep (<160ms) across top-edge Dynamic Island -> MUST NOT expand!
    tracker.OnPointerEnter();
    CHECK(!tracker.Tick(0.100f) && !tracker.IsExpanded(), "100ms sweep must not misfire");
    tracker.OnPointerLeave();
    CHECK(!tracker.Tick(0.100f) && !tracker.IsExpanded(), "left before 160ms stays collapsed");

    // Deliberate hover (>=160ms) -> expands
    tracker.OnPointerEnter();
    CHECK(tracker.Tick(0.170f) && tracker.IsExpanded(), "170ms hover confirms expansion");

    // Brief leave (<380ms) and re-enter -> stays expanded (no flicker)
    tracker.OnPointerLeave();
    CHECK(!tracker.Tick(0.200f) && tracker.IsExpanded(), "200ms leave debounced");
    tracker.OnPointerEnter();
    CHECK(!tracker.Tick(0.250f) && tracker.IsExpanded(), "re-enter cancels leave timer");

    // Full leave (>=380ms) -> collapses
    tracker.OnPointerLeave();
    CHECK(tracker.Tick(0.400f) && !tracker.IsExpanded(), "400ms leave collapses cleanly");
    PASS_TEST();
}

// 5. Popup 4-Edge Auto-Flip across all screen corners
static void Test_Popup4EdgeFlip_AllCorners() {
    const Rect workArea{0.0f, 0.0f, 1280.0f, 720.0f};
    const Vec2 menuSize{240.0f, 260.0f};

    // Bottom-right corner anchor -> must flip BOTH left and up!
    const Rect brAnchor{1200.0f, 680.0f, 40.0f, 24.0f};
    const Rect flipped = ComputeFlippedPopupRect(brAnchor, menuSize, workArea, PopupPlacement::BottomLeft);
    CHECK(flipped.x + flipped.w <= workArea.w - 8.0f, "flipped inside right edge");
    CHECK(flipped.y + flipped.h <= workArea.h - 8.0f, "flipped inside bottom edge");
    CHECK(flipped.y < brAnchor.y, "must flip upward above bottom-right anchor");

    // Top-edge tooltip anchor -> TopCenter must flip downward!
    const Rect topAnchor{600.0f, 4.0f, 80.0f, 24.0f};
    const Rect tip = ComputeFlippedPopupRect(topAnchor, Vec2{160.0f, 48.0f}, workArea, PopupPlacement::TopCenter);
    CHECK(tip.y >= topAnchor.y + topAnchor.h, "top-edge tooltip must flip below anchor");
    PASS_TEST();
}

// 6. UTF-8 Safe Truncation (64KB Clipboard Cap without splitting multi-byte Chinese chars)
static void Test_TruncateUtf8Safe_MultiByteBoundary() {
    const std::string cn = "你好世界"; // 4 chars * 3 bytes = 12 bytes
    const std::string cut = TruncateUtf8Safe(cn, 7); // 7 bytes splits 3rd char -> must step back to 6 bytes ("你好")!
    CHECK(cut == "你好", "UTF-8 truncation must never split a multi-byte CJK character");
    PASS_TEST();
}

// 7. Desktop 0fps Idle Sleep Verification
static void Test_Desktop0fpsIdleSleep_ZeroRedrawWhenQuiescent() {
    UIDocument doc;
    CHECK(doc.LoadViewFromString(R"(<Box Id="root" />)"), "load simple view");
    doc.ClearDirty();
    CHECK(!doc.NeedsRedraw() && !doc.HasActiveAnimations(), "quiescent desktop document must sleep at 0fps");
    CHECK(!doc.Update(0.016f) && !doc.NeedsRedraw(), "idle update must not trigger redraw");
    PASS_TEST();
}

int main() {
    Test_HitTestGrid_ScrollOffset_And_ClipRect_Rejection();
    Test_HitTestGrid_LargeOverlay_And_DynamicTransformHit();
    Test_GestureDrag_4pxThreshold_And_EscBlurCancel();
    Test_HoverIntent_160msConfirm_And_380msLeaveDebounce();
    Test_Popup4EdgeFlip_AllCorners();
    Test_TruncateUtf8Safe_MultiByteBoundary();
    Test_Desktop0fpsIdleSleep_ZeroRedrawWhenQuiescent();

    std::cout << "\nNovaUI v0.7.0 Tests: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
