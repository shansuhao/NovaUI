#include "ScenarioHarness.h"
#include "NovaUI3/Widgets/Views/DataGrid.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .fm { background: var(--surface-0); padding: 12px; gap: 10px; }
        .pane { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 10px; }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="fm" LastChildFill="true">
    <HStack DockPanel.Dock="Top" Height="34" Gap="10">
        <Breadcrumb Path="E:/MyProject/NovaUI/core/widgets/views" MaxVisible="5" FlexGrow="1" />
        <Badge Text="100,000 items (virtualized)" Variant="accent" />
    </HStack>
    <StatusBar DockPanel.Dock="Bottom" Height="26" LeftText="100,000 items" CenterText="Sorted by Name (ASC)" RightText="4.2 GB free" />
    <SplitView Orientation="Horizontal" SplitRatio="0.22" MinPaneSize="160" MaxPaneSize="280">
        <NavigationView Class="pane" Items="Quick Access,Desktop,Documents,Downloads,NovaUI,Drives" SelectedKey="NovaUI" />
        <DataGrid Id="grid" Class="pane" RowHeight="30" HeaderHeight="34" />
    </SplitView>
</DockPanel>
)XML");

    if (auto dg = std::dynamic_pointer_cast<novaui3::DataGridWidget>(doc.Root()->FindById("grid"))) {
        dg->SetColumns({
            {"name", "Name", 240.0f, true},
            {"type", "Type", 120.0f, true},
            {"size", "Size", 100.0f, true},
            {"modified", "Modified", 160.0f, true}
        });
        std::vector<novaui3::DataGridWidget::Row> rows;
        rows.reserve(1000);
        for (int i = 0; i < 1000; ++i) {
            rows.push_back({
                {"name", "Widget_" + std::to_string(i) + ".cpp"},
                {"type", "C++ Source"},
                {"size", std::to_string(2 + (i % 18)) + " KB"},
                {"modified", "2026-12-17 08:00"}
            });
        }
        dg->SetRows(std::move(rows));
        dg->SortByColumn("name", true);
    }

    novaui3::WindowDesc desc;
    desc.title = "Scenario 06 — File Manager";
    desc.widthDip = 1040;
    desc.heightDip = 660;
    return novaui3::scenarios::RunScenarioApp(argc, argv, desc, doc);
}
