#include <cassert>
#include <iostream>
#include <memory>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/ListView.gen.hpp"
#include "NovaUI3/Widgets/Overlays/Drawer.h"
#include "NovaUI3/Widgets/Overlays/ModalDialog.h"
#include "NovaUI3/Widgets/Overlays/Toast.h"
#include "NovaUI3/Widgets/Primitives/Skeleton.h"
#include "NovaUI3/Widgets/Views/DataGrid.h"
#include "NovaUI3/Widgets/Views/ListView.h"
#include "NovaUI3/Widgets/Views/TreeView.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace {

void TestBigDataVirtualizedViews() {
    novaui3::RegisterBuiltInWidgets();
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="600" Height="400">
    <ListView Id="lv" ItemHeight="32" MultiSelect="true" />
    <TreeView Id="tv" IndentPx="18" RowHeight="28" />
    <DataGrid Id="dg" RowHeight="30" HeaderHeight="36" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));

    auto lv = std::dynamic_pointer_cast<novaui3::ListViewWidget>(doc.Root()->FindById("lv"));
    auto tv = std::dynamic_pointer_cast<novaui3::TreeViewWidget>(doc.Root()->FindById("tv"));
    auto dg = std::dynamic_pointer_cast<novaui3::DataGridWidget>(doc.Root()->FindById("dg"));
    assert(lv && tv && dg);
    assert(!novaui3::generated::ListViewGen::DefaultNxml().empty());

    // 100k rows virtual windowing + multi-select
    lv->SetItemCount(100000);
    auto [s, e] = lv->VisibleRange(3200.0f, 320.0f, 2);
    assert(s == 98 && e == 113);
    lv->SelectIndex(10);
    lv->SelectIndex(15, false, true); // Shift range: 10..15 (6 items)
    assert(lv->SelectedIndices().size() == 6);
    lv->SelectIndex(12, true, false); // Ctrl toggle off 12 -> 5 items
    assert(lv->SelectedIndices().size() == 5);

    // TreeView expand/collapse flat projection
    auto rootNode = std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"src", "src", false, {}});
    rootNode->children.push_back(std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"main", "main.cpp", false, {}}));
    tv->AddRootNode(rootNode);
    assert(tv->FlattenedVisible().size() == 1);
    tv->ToggleExpanded("src");
    auto flat = tv->FlattenedVisible();
    assert(flat.size() == 2 && flat[1].depth == 1);

    // DataGrid sort + column resize + virtual range
    dg->SetColumns({{"name", "Name", 150.0f, true}, {"size", "Size", 80.0f, true}});
    dg->SetRows({{{"name", "z.cpp"}}, {{"name", "a.cpp"}}, {{"name", "m.cpp"}}});
    dg->SortByColumn("name", true);
    assert(dg->Rows()[0].at("name") == "a.cpp");
    dg->ResizeColumn(0, 220.0f);
    assert(dg->Columns()[0].width == 220.0f);

    std::cout << "[PASS] TestBigDataVirtualizedViews\n";
}

void TestModalDrawerToastAndSkeleton() {
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="600" Height="400">
    <ModalDialog Id="md" Title="Confirm Delete" ConfirmText="Delete" CancelText="Cancel" />
    <Drawer Id="dr" Edge="Right" Size="320" />
    <Toast Id="ts" DurationSec="2.0" />
    <Skeleton Id="sk" Shape="Circle" Animated="true" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));

    auto md = std::dynamic_pointer_cast<novaui3::ModalDialogWidget>(doc.Root()->FindById("md"));
    auto dr = std::dynamic_pointer_cast<novaui3::DrawerWidget>(doc.Root()->FindById("dr"));
    auto ts = std::dynamic_pointer_cast<novaui3::ToastWidget>(doc.Root()->FindById("ts"));
    auto sk = std::dynamic_pointer_cast<novaui3::SkeletonWidget>(doc.Root()->FindById("sk"));
    assert(md && dr && ts && sk);

    bool confirmed = false;
    auto c = md->OnConfirmed().Connect([&]() { confirmed = true; });
    md->Open(doc.Overlays());
    assert(md->IsOpen() && doc.Overlays().HasModal());
    assert(md->WrapFocusTrap(2, 1, 3) == 0);
    assert(md->WrapFocusTrap(0, -1, 3) == 2);
    md->Confirm(doc.Overlays());
    assert(!md->IsOpen() && confirmed && !doc.Overlays().HasModal());

    dr->Open(doc.Overlays());
    assert(dr->IsOpen() && dr->OnTickCustom(0.05f));
    dr->Close(doc.Overlays());
    assert(!dr->IsOpen());

    auto tid = ts->Push("Saved", false);
    assert(tid != 0 && ts->Manager().ActiveToasts().size() == 1);
    ts->OnTickCustom(2.5f);
    assert(ts->Manager().ActiveToasts().empty());

    assert(sk->IsCircle() && sk->OnTickCustom(0.05f));

    std::cout << "[PASS] TestModalDrawerToastAndSkeleton\n";
}

} // namespace

int main() {
    TestBigDataVirtualizedViews();
    TestModalDrawerToastAndSkeleton();
    std::cout << "ALL NovaUIWave4Tests PASSED!\n";
    return 0;
}
