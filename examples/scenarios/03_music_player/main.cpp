#include "ScenarioHarness.h"
#include <cmath>
#include "NovaUI3/Widgets/Inputs/Slider.h"
#include "NovaUI3/Widgets/Primitives/ProgressBar.h"
#include "NovaUI3/Widgets/Views/ListView.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .player { background: var(--surface-0); padding: 14px; gap: 12px; }
        .card { background: var(--surface-1); border-radius: 10px; border-width: 1px; border-color: var(--border-subtle); padding: 14px; gap: 10px; }
        .track-title { font-size: 18px; font-weight: bold; color: var(--text-primary); }
        .artist { font-size: 13px; color: var(--text-secondary); }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="player" LastChildFill="true">
    <HStack DockPanel.Dock="Bottom" Class="card" Height="78" Gap="14">
        <Avatar Name="Nova Sound" Size="48" />
        <VStack FlexGrow="1" Gap="6">
            <TextBlock Text="Midnight Horizon (Lossless FLAC 24-bit)" Class="track-title" />
            <Slider Id="seek" Min="0" Max="245" Value="96" Height="22" />
        </VStack>
        <Button Text="Prev" Width="64" />
        <Button Text="Play" Variant="primary" Width="72" />
        <Button Text="Next" Width="64" />
    </HStack>
    <Grid Columns="260, *" ColumnGap="12">
        <VStack Grid.Column="0" Class="card">
            <TextBlock Text="LIBRARY" Class="artist" />
            <NavigationView Items="Listen Now,Favorites,Albums,Playlists,Equalizer" SelectedKey="Listen Now" FlexGrow="1" />
        </VStack>
        <VStack Grid.Column="1" Class="card">
            <HStack Height="28" Gap="8">
                <TextBlock Text="Up Next Queue" Class="track-title" FlexGrow="1" />
                <Badge Text="FLAC 96kHz" Variant="success" />
            </HStack>
            <ProgressBar Id="spectrum" Progress="0.68" Height="10" />
            <ListView Id="queue" ItemHeight="34" FlexGrow="1" />
        </VStack>
    </Grid>
</DockPanel>
)XML");

    if (auto lv = std::dynamic_pointer_cast<novaui3::ListViewWidget>(doc.Root()->FindById("queue"))) {
        lv->SetItemCount(24);
        lv->SelectIndex(2);
    }

    float phase = 0.0f;
    novaui3::win32::Win32WindowOptions opts;
    opts.title = L"Scenario 03 — Music Player";
    opts.frameless = true;
    opts.widthDip = 980;
    opts.heightDip = 600;
    return novaui3::scenarios::RunScenarioApp(argc, argv, opts, doc, nullptr, [&](float dt, novaui3::IRenderBackend&) {
        phase += dt * 4.0f;
        if (auto pb = std::dynamic_pointer_cast<novaui3::ProgressBarWidget>(doc.Root()->FindById("spectrum"))) {
            pb->SetProgress(0.5f + 0.35f * std::sin(phase));
        }
        return true;
    });
}
