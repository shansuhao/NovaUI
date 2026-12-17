#include "ScenarioHarness.h"
#include "NovaUI3/Widgets/Inputs/ColorPicker.h"
#include "NovaUI3/Widgets/Inputs/ComboBox.h"
#include "NovaUI3/Widgets/Inputs/DatePicker.h"
#include "NovaUI3/Widgets/Inputs/NumberBox.h"
#include "NovaUI3/Widgets/Inputs/ToggleSwitch.h"
#include "NovaUI3/Widgets/Overlays/Toast.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .root { background: var(--surface-0); padding: 14px; gap: 12px; }
        .pane { background: var(--surface-1); border-radius: 8px; border-width: 1px; border-color: var(--border-subtle); padding: 14px; gap: 12px; }
        .heading { font-size: 16px; font-weight: bold; color: var(--text-primary); }
        .sub { font-size: 12px; color: var(--text-secondary); }
    )NSS");
    doc.LoadViewFromString(R"XML(
<SplitView Class="root" Orientation="Horizontal" SplitRatio="0.24" MinPaneSize="180" MaxPaneSize="280">
    <NavigationView Class="pane" Items="Appearance,Display,Privacy,Notifications,Shortcuts,About" SelectedKey="Appearance" />
    <ScrollView Class="pane" VerticalScroll="true">
        <VStack Gap="12">
            <HStack Height="32" Gap="8">
                <TextBlock Text="Appearance & Personalization" Class="heading" FlexGrow="1" />
                <Badge Text="Live Preview" Variant="success" />
            </HStack>
            <Card Title="Theme & Accent" Subtitle="WCAG AA >= 4.5:1 Dark / Light Semantic Tokens" Height="64" />
            <Grid Columns="*, 180" Rows="36, 36, 36, 36" RowGap="10" ColumnGap="12">
                <TextBlock Grid.Row="0" Grid.Column="0" Text="Enable Mica Translucent Backdrop" />
                <ToggleSwitch Grid.Row="0" Grid.Column="1" IsOn="true" />
                <TextBlock Grid.Row="1" Grid.Column="0" Text="Interface Language" />
                <ComboBox Grid.Row="1" Grid.Column="1" Items="English,简体中文,日本語" SelectedIndex="1" Height="30" />
                <TextBlock Grid.Row="2" Grid.Column="0" Text="Animation Speed Scale" />
                <NumberBox Grid.Row="2" Grid.Column="1" Min="0.5" Max="2.0" Step="0.1" Precision="1" Value="1.0" Height="30" />
                <TextBlock Grid.Row="3" Grid.Column="0" Text="Accent Color & Schedule Date" />
                <HStack Grid.Row="3" Grid.Column="1" Gap="6">
                    <ColorPicker Hex="#0A84FF" Width="64" Height="30" />
                    <DatePicker Date="2026-12-17" FlexGrow="1" Height="30" />
                </HStack>
            </Grid>
            <Toast Id="toast" DurationSec="3.0" />
        </VStack>
    </ScrollView>
</SplitView>
)XML");

    novaui3::WindowDesc desc;
    desc.title = "Scenario 07 — System Settings Center";
    desc.widthDip = 1000;
    desc.heightDip = 640;
    return novaui3::scenarios::RunScenarioApp(argc, argv, desc, doc);
}
