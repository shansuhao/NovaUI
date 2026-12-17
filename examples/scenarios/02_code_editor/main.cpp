#include "ScenarioHarness.h"
#include "NovaUI3/Widgets/Inputs/TextBox.h"
#include "NovaUI3/Widgets/Views/StatusBar.h"
#include "NovaUI3/Widgets/Views/TabView.h"
#include "NovaUI3/Widgets/Views/TreeView.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .ide { background: var(--surface-0); padding: 8px; gap: 8px; }
        .pane { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 8px; }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="ide" LastChildFill="true">
    <MenuBar DockPanel.Dock="Top" Height="30" Menus="File,Edit,Selection,View,Run,Help" />
    <StatusBar DockPanel.Dock="Bottom" Id="status" Height="26" LeftText="main* · NovaUI" CenterText="UTF-8 · LF" RightText="Ln 12, Col 24 · C++20" />
    <SplitView Orientation="Horizontal" SplitRatio="0.24" MinPaneSize="160" MaxPaneSize="320">
        <VStack Class="pane">
            <TreeView Id="files" FlexGrow="1" />
        </VStack>
        <VStack Class="pane" Gap="6">
            <TabView Id="tabs" Height="34" Tabs="main.cpp,Document.cpp,default.nss" SelectedIndex="0" Closable="true" />
            <TextBox Id="editor" Multiline="true" FlexGrow="1" Placeholder="Write C++20 code..." />
        </VStack>
    </SplitView>
</DockPanel>
)XML");

    if (auto tv = std::dynamic_pointer_cast<novaui3::TreeViewWidget>(doc.Root()->FindById("files"))) {
        auto src = std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"src", "core/src", true, {}});
        src->children.push_back(std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"doc", "Document.cpp", false, {}}));
        src->children.push_back(std::make_shared<novaui3::TreeNodeData>(novaui3::TreeNodeData{"el", "Element.cpp", false, {}}));
        tv->AddRootNode(src);
        tv->SelectNode("doc");
    }
    if (auto ed = std::dynamic_pointer_cast<novaui3::TextBoxWidget>(doc.Root()->FindById("editor"))) {
        ed->SetTextValue("int main() { return novaui3::NovaApplication::Run(); }");
        ed->SelectWordAt(20);
        doc.FocusElement(ed);
    }

    novaui3::win32::Win32WindowOptions opts;
    opts.title = L"Scenario 02 — Code Editor";
    opts.widthDip = 1040;
    opts.heightDip = 680;
    return novaui3::scenarios::RunScenarioApp(argc, argv, opts, doc);
}
