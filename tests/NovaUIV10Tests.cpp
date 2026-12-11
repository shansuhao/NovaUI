#include <iostream>
#include <string>
#include <vector>
#include "NovaUI3/Controls.h"
#include "NovaUI3/Document.h"
#include "NovaUI3/FocusScope.h"
#include "NovaUI3/ShelfRowAtlas.h"
#include "NovaUI3/VfsAssetManager.h"
#include "NovaUI3BackendD3D12/D3D12BatchBuilder.h"
#include "NovaUI3DevTools/InspectorOverlay.h"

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

// 1. FocusScope: Modal Trap, Restore & 4-Way Gamepad Directional Navigation
static void Test_FocusScope_ModalTrap_Restore_And_Gamepad4Way() {
    FocusScopeManager focus;
    ElementHandle btnA{1, 1}, btnB{2, 1}, btnC{3, 1}, modalOk{10, 1}, modalCancel{11, 1};

    focus.SetBaseScope({
        {btnA, Rect{0, 0, 100, 40}, true},
        {btnB, Rect{120, 0, 100, 40}, true},
        {btnC, Rect{0, 60, 100, 40}, true}
    });
    focus.SetFocus(btnA);

    CHECK(focus.NavigateDirectional(NavDirection::Right) == btnB, "Gamepad Right -> btnB");
    CHECK(focus.NavigateDirectional(NavDirection::Left) == btnA, "Gamepad Left -> btnA");
    CHECK(focus.NavigateDirectional(NavDirection::Down) == btnC, "Gamepad Down -> btnC");

    // Open Modal Dialog -> traps Tab strictly inside modal!
    focus.PushModalTrap({
        {modalOk, Rect{200, 200, 80, 32}, true},
        {modalCancel, Rect{300, 200, 80, 32}, true}
    });
    CHECK(focus.IsModalTrapped() && focus.Focused() == modalOk, "Modal focuses first enabled item");
    CHECK(focus.MoveTab(+1) == modalCancel, "Tab cycles inside modal");
    CHECK(focus.MoveTab(+1) == modalOk, "Tab wraps inside modal, never leaks to base scope");

    // Close Modal -> restores exact focus back to btnC!
    focus.PopModalAndRestore();
    CHECK(!focus.IsModalTrapped() && focus.Focused() == btnC, "PopModal restores previous focus");
    PASS_TEST();
}

// 2. TextInputController: UTF-8 atomic backspace, 64KB paste cap & Undo/Redo
static void Test_TextInput_Utf8_PasteCap_And_UndoRedo() {
    TextInputController ti;
    ti.InsertUtf8("你好");
    CHECK(ti.Text() == "你好", "insert UTF-8");
    CHECK(ti.Backspace() && ti.Text() == "你", "atomic CJK backspace");
    CHECK(ti.Undo() && ti.Text() == "你好", "Undo restores CJK char");
    CHECK(ti.Redo() && ti.Text() == "你", "Redo reapplies backspace");

    // 100KB paste must be safely capped to <= 64KB
    const std::string huge(100u * 1024u, 'A');
    ti.SetText("");
    ti.PasteUtf8(huge);
    CHECK(ti.Text().size() == TextInputController::kMaxPasteBytes, "100KB paste capped safely at 64KB");
    PASS_TEST();
}

// 3. ContextMenuModel (4-Zone, Disabled Skip) & ToastManager (Max 3, Hover Pause, Undo)
static void Test_ContextMenu_And_ToastManager() {
    ContextMenuModel menu;
    bool executedGit = false;
    menu.AddZone({"文件操作", {{"open", "打开", "Enter", false, false, nullptr}}});
    menu.AddZone({"视图与快捷", {{"paste", "粘贴", "Ctrl+V", true, false, nullptr}}}); // disabled!
    menu.AddZone({"开发扩展", {{"git", "在 Git Bash 中打开", "G", false, false, [&]() { executedGit = true; }}}});

    CHECK(menu.MoveFocus(+1) && menu.FocusedItemId() == "open", "first enabled item");
    CHECK(menu.MoveFocus(+1) && menu.FocusedItemId() == "git", "disabled 'paste' automatically skipped");
    CHECK(menu.ExecuteFocused() && executedGit, "focused menu item executed");

    ToastManager toasts;
    bool undone = false;
    auto t1 = toasts.Push("Toast 1", 3.0f);
    (void)toasts.Push("Toast 2", 3.0f);
    (void)toasts.Push("已移到回收站", 3.0f, false, "撤销", [&]() { undone = true; });
    auto t4 = toasts.Push("Toast 4", 3.0f); // Evicts Toast 1 (max 3)
    CHECK(toasts.ActiveToasts().size() == 3 && toasts.ActiveToasts().front().id != t1, "max 3 toasts enforced");

    toasts.SetHovered(t4, true);
    toasts.Tick(3.5f); // t4 paused because hovered; t2 & t3 expire -> Wait: trigger t3 before expiring!
    CHECK(toasts.ActiveToasts().size() == 1 && toasts.ActiveToasts()[0].id == t4, "hovered toast pauses countdown");

    auto tUndo = toasts.Push("可撤销操作", 3.0f, false, "撤销", [&]() { undone = true; });
    CHECK(toasts.TriggerAction(tUndo) && undone, "Undo action executed & dismissed");
    PASS_TEST();
}

// 4. ShelfRowAtlas: 2048x2048 R8 (4MB) Packing + Full Epoch Reset
static void Test_ShelfRowAtlas_Packing_And_EpochReset() {
    ShelfRowAtlas atlas(2048, 2048, 1);
    CHECK(atlas.VramBytesR8() == 4u * 1024u * 1024u, "2048x2048 R8 must be exactly 4MB VRAM");

    // Pack 4,000 CJK 24x24 glyphs without overflowing a single 2048x2048 sheet!
    for (int i = 0; i < 4000; ++i) {
        auto r = atlas.Allocate(24, 24);
        CHECK(r.valid, "4000 CJK glyphs must pack cleanly");
    }
    CHECK(atlas.CurrentEpoch() == 1u, "4000 24x24 glyphs fit inside single epoch");

    // Small 128x128 atlas forced to overflow -> must trigger clean Epoch Reset!
    ShelfRowAtlas smallAtlas(128, 128, 1);
    const std::uint32_t e0 = smallAtlas.CurrentEpoch();
    for (int i = 0; i < 20; ++i) {
        auto r = smallAtlas.Allocate(40, 40);
        CHECK(r.valid, "allocation after epoch reset must succeed");
    }
    CHECK(smallAtlas.CurrentEpoch() > e0, "full atlas must atomically bump epoch");
    PASS_TEST();
}

// 5. VfsAssetManager: Corrupted PAK & Missing Texture Safe Fallback
static void Test_VfsAssetManager_CorruptPak_And_FallbackTexture() {
    VfsAssetManager vfs;
    const std::vector<std::byte> badPak = {std::byte{'B'}, std::byte{'A'}, std::byte{'D'}};
    auto pakRes = vfs.MountPakBytes("broken.pak", badPak);
    CHECK(pakRes.IsErr(), "corrupted PAK header must return Err without crashing");

    auto tex = vfs.LoadRgbaOrFallback("vfs://icons/nonexistent.png");
    CHECK(tex.isFallback && tex.width == 16 && tex.height == 16 && tex.rgbaPixels.size() == 16u * 16u * 4u,
          "missing texture must fall back to built-in 16x16 checkerboard");
    PASS_TEST();
}

// 6. D3D12BatchBuilder: 200-Node HUD Coalesces into <= 15 DrawCalls + Separate Shadow Pass
static void Test_D3D12BatchBuilder_200NodeHud_DrawCallBudget() {
    FrameRingBuffer ring(3);
    auto& snap = ring.BeginFrame(0, ViewportMetrics{});

    // Emit 20 shadows, 120 rounded rects, and 60 UTF-8 text commands = 200 HUD nodes
    for (int i = 0; i < 20; ++i) {
        SnapshotCmd s{};
        s.kind = SnapshotCmdKind::Shadow;
        s.rect = Rect{static_cast<float>(i * 10), 10, 60, 60};
        snap.Push(s);
    }
    for (int i = 0; i < 120; ++i) {
        SnapshotCmd r{};
        r.kind = SnapshotCmdKind::RoundedRect;
        r.rect = Rect{static_cast<float>(i * 8), 20, 48, 48};
        snap.Push(r);
    }
    for (int i = 0; i < 60; ++i) {
        SnapshotCmd t{};
        t.kind = SnapshotCmdKind::TextUtf8;
        t.utf8Text = "HP 780";
        snap.Push(t);
    }

    d3d12::D3D12BatchBuilder builder;
    builder.BuildFromSnapshot(snap);
    CHECK(builder.Instances().size() == 200u, "all 200 instances preserved");
    CHECK(builder.DrawCallCount() == 3u && builder.DrawCallCount() <= 15u,
          "200-node HUD must coalesce into <= 15 DrawCalls (3 passes: Shadow / SDF / Glyph)");
    PASS_TEST();
}

// 7. F12 InspectorOverlay: Dormant 0 work vs Open Tree Inspection & Live Padding
static void Test_DevTools_InspectorOverlay_DormantVsOpen() {
    UIDocument doc;
    CHECK(doc.LoadViewFromString(R"(<Box Id="root"><Text Id="lbl" Text="Hi" /></Box>)"), "load view");

    InspectorOverlay inspector;
    CHECK(inspector.InspectTree(doc.Root().get()).empty(), "dormant inspector does 0 tree inspection");

    inspector.Toggle();
    auto nodes = inspector.InspectTree(doc.Root().get());
    CHECK(nodes.size() == 2 && nodes[0].id == "root" && nodes[1].id == "lbl", "open inspector returns live visual tree");
    CHECK(inspector.ApplyLivePaddingOverride(doc.Root().get(), Edges::All(16.0f)), "live padding override applied");
    CHECK(HasDirty(doc.Root()->dirtyFlags, DirtyFlags::Layout), "live override marks element dirty");
    PASS_TEST();
}

int main() {
    Test_FocusScope_ModalTrap_Restore_And_Gamepad4Way();
    Test_TextInput_Utf8_PasteCap_And_UndoRedo();
    Test_ContextMenu_And_ToastManager();
    Test_ShelfRowAtlas_Packing_And_EpochReset();
    Test_VfsAssetManager_CorruptPak_And_FallbackTexture();
    Test_D3D12BatchBuilder_200NodeHud_DrawCallBudget();
    Test_DevTools_InspectorOverlay_DormantVsOpen();

    std::cout << "\nNovaUI v1.0.0 Tests: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
