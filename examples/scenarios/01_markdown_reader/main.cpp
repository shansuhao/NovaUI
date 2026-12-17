#include "ScenarioHarness.h"
#include "NovaUI3/Widgets/Primitives/RichText.h"
#include "NovaUI3/Widgets/Views/TreeView.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .shell { background: var(--surface-0); padding: 12px; gap: 12px; }
        .pane { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 14px; gap: 10px; }
        .title { font-size: 18px; font-weight: bold; color: var(--text-primary); }
        .body { font-size: 13px; color: var(--text-secondary); }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="shell" LastChildFill="true">
    <HStack DockPanel.Dock="Top" Height="36" Gap="8">
        <TextBlock Text="NovaReader — Markdown Document Viewer" Class="title" FlexGrow="1" />
        <Badge Text="v3.0" Variant="accent" />
        <Button Id="themeBtn" Text="Toggle Theme" Variant="secondary" />
    </HStack>
    <SplitView Orientation="Horizontal" SplitRatio="0.26" MinPaneSize="180" MaxPaneSize="320">
        <VStack Class="pane">
            <TextBlock Text="OUTLINE" Class="body" />
            <TreeView Id="outline" FlexGrow="1" />
        </VStack>
        <ScrollView Class="pane" VerticalScroll="true">
            <VStack Gap="12">
                <TextBlock Text="1. NovaUI Declarative Architecture" Class="title" />
                <RichText Id="lead" Height="26" />
                <Divider />
                <TextBlock Text="Zero Windows.h in NovaUICore. 56 self-registering widgets compiled in a single NovaUIC --batch pass with WCAG AA Dark & Light themes." Class="body" />
                <Card Title="Design Standard" Subtitle="4px/8px Grid · Concentric Radii · Rounded Rectangles Only" Height="74" />
            </VStack>
        </ScrollView>
    </SplitView>
</DockPanel>
)XML");

    if (auto tv = std::dynamic_pointer_cast<novaui3::TreeViewWidget>(doc.Root()->FindById("outline"))) {
        auto c1 = std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"arch", "1. Architecture", true, {}});
        c1->children.push_back(std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"core", "1.1 Core Kernel", false, {}}));
        c1->children.push_back(std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"novauic", "1.2 NovaUIC --batch", false, {}}));
        auto c2 = std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"anim", "2. Animation Engine", false, {}});
        tv->AddRootNode(c1);
        tv->AddRootNode(c2);
        tv->SelectNode("core");
    }
    if (auto rt = std::dynamic_pointer_cast<novaui3::RichTextWidget>(doc.Root()->FindById("lead"))) {
        rt->AddSpan({L"Built with ", std::nullopt, novaui3::FontWeight::Regular, false});
        rt->AddSpan({L"C++20 + Yoga + Direct2D 1.3", novaui3::Color(10, 132, 255, 255), novaui3::FontWeight::Bold, true});
    }

    novaui3::win32::Win32WindowOptions opts;
    opts.title = L"Scenario 01 — Markdown Reader";
    opts.widthDip = 960;
    opts.heightDip = 620;
    return novaui3::scenarios::RunScenarioApp(argc, argv, opts, doc);
}
