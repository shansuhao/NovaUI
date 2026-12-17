#include "ScenarioHarness.h"
#include "NovaUI3/Widgets/System/AppBar.h"
#include "NovaUI3/Widgets/System/FileDropTarget.h"
#include "NovaUI3/Widgets/System/GlobalHotkey.h"

int main(int argc, char** argv) {
    novaui3::UIDocument doc;
    doc.LoadStyleSheetFromString(R"NSS(
        .shell { background: var(--surface-0); padding: 10px; gap: 12px; }
        .island { background: var(--surface-1); border-radius: 10px; border-width: 1px; border-color: var(--border-subtle); padding: 10px 14px; gap: 10px; }
        .dock { background: var(--surface-1); border-radius: 12px; border-width: 1px; border-color: var(--border-subtle); padding: 8px 16px; gap: 12px; }
    )NSS");
    doc.LoadViewFromString(R"XML(
<DockPanel Class="shell" LastChildFill="true">
    <AppBar DockPanel.Dock="Top" Edge="Top" Thickness="38" Class="island">
        <HStack Height="32" Gap="12">
            <Badge Text="NovaShell" Variant="accent" />
            <TextBlock Text="Dynamic Island · 160ms Hover Intent · Zero Win32 Leak" FlexGrow="1" />
            <TextBlock Text="23:45 · CPU 4%" />
        </HStack>
    </AppBar>
    <HStack DockPanel.Dock="Bottom" Class="dock" Height="56" Gap="12">
        <Button Text="Files" Width="76" />
        <Button Text="Terminal" Width="88" />
        <Button Text="Editor" Width="76" />
        <Button Text="Music" Width="76" />
        <Button Text="Settings" Variant="primary" Width="88" />
    </HStack>
    <VStack Gap="12">
        <GlobalHotkey Id="hk" Shortcut="Ctrl+Alt+Space" />
        <Card Title="Global Launcher (Ctrl+Alt+Space)" Subtitle="Mica Frameless Window + System Tray + File Drop Shelf" Height="74" />
        <FileDropTarget Id="drop" AcceptExtensions=".exe,.lnk,.png" Class="island" Height="96">
            <TextBlock Text="Drop .exe / .lnk / .png files here to pin to Dock" />
        </FileDropTarget>
    </VStack>
</DockPanel>
)XML");

    novaui3::WindowDesc desc;
    desc.title = "Scenario 10 — Desktop Shell Suite";
    desc.frameless = true;
    desc.micaBackdrop = true;
    desc.widthDip = 960;
    desc.heightDip = 560;
    return novaui3::scenarios::RunScenarioApp(
        argc, argv, desc, doc,
        [&](novaui3::IPlatformWindow& win) {
            win.AddTrayIcon(1, "NovaShell Suite");
            if (auto hk = std::dynamic_pointer_cast<novaui3::GlobalHotkeyWidget>(doc.Root()->FindById("hk"))) {
                win.RegisterGlobalHotkey(101, hk->Spec());
            }
        });
}
