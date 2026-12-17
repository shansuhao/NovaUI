#include "ScenarioHarness.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .board { background: var(--surface-0); padding: 14px; gap: 12px; }
        .col { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 12px; gap: 10px; }
        .col-title { font-size: 14px; font-weight: bold; color: var(--text-primary); }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="board" LastChildFill="true">
    <HStack DockPanel.Dock="Top" Height="36" Gap="10">
        <TextBlock Text="NovaBoard — Sprint 24 Kanban" Class="col-title" FlexGrow="1" />
        <Avatar Name="Suhao Shan" Size="28" />
        <Badge Text="12 Tasks" Variant="accent" />
        <Button Text="+ New Issue" Variant="primary" Width="108" />
    </HStack>
    <Grid Columns="*, *, *" ColumnGap="12">
        <VStack Grid.Column="0" Class="col">
            <HStack Height="24"><TextBlock Text="To Do" Class="col-title" FlexGrow="1" /><Badge Text="2" /></HStack>
            <Card Title="F12 DevTools Tree Inspector" Subtitle="P1 · DevTools" Height="74" />
            <Card Title="CMake SDK Install Rules" Subtitle="P2 · Packaging" Height="74" />
        </VStack>
        <VStack Grid.Column="1" Class="col">
            <HStack Height="24"><TextBlock Text="In Progress" Class="col-title" FlexGrow="1" /><Badge Text="2" Variant="warning" /></HStack>
            <Card Title="10 Real-World Scenario Apps" Subtitle="P0 · Platform Isolated" Height="74" />
            <ProgressBar Progress="0.80" Height="8" />
            <Card Title="DirectWrite HitTest & IME" Subtitle="P0 · Core Text" Height="74" />
        </VStack>
        <VStack Grid.Column="2" Class="col">
            <HStack Height="24"><TextBlock Text="Done" Class="col-title" FlexGrow="1" /><Badge Text="2" Variant="success" /></HStack>
            <Card Title="56 Self-Registering Widgets" Subtitle="Wave 1-5 Complete" Height="74" />
            <Card Title="6-Module Animation Engine" Subtitle="Timeline + FSM + Spring" Height="74" />
        </VStack>
    </Grid>
</DockPanel>
)XML");

    novaui3::WindowDesc desc;
    desc.title = "Scenario 08 — Kanban Project Board";
    desc.widthDip = 1040;
    desc.heightDip = 640;
    return novaui3::scenarios::RunScenarioApp(argc, argv, desc, doc);
}
