#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/DatePicker.gen.hpp"
#include "NovaUI3/Widgets/Inputs/ColorPicker.h"
#include "NovaUI3/Widgets/Inputs/DatePicker.h"
#include "NovaUI3/Widgets/Inputs/Rating.h"
#include "NovaUI3/Widgets/System/AppBar.h"
#include "NovaUI3/Widgets/System/FileDropTarget.h"
#include "NovaUI3/Widgets/System/GlobalHotkey.h"
#include "NovaUI3/Widgets/System/TrayIcon.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3/Widgets/Windows/FramelessWindow.h"
#include "NovaUI3/Widgets/Windows/Window.h"

namespace {

void TestPickersAndRating() {
    novaui3::RegisterBuiltInWidgets();
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="400" Height="300">
    <DatePicker Id="dp" Date="2024-02-29" />
    <ColorPicker Id="cp" Hex="#0A84FF" Alpha="1.0" />
    <Rating Id="rt" Value="3.5" MaxStars="5" AllowHalf="true" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));

    auto dp = std::dynamic_pointer_cast<novaui3::DatePickerWidget>(doc.Root()->FindById("dp"));
    auto cp = std::dynamic_pointer_cast<novaui3::ColorPickerWidget>(doc.Root()->FindById("cp"));
    auto rt = std::dynamic_pointer_cast<novaui3::RatingWidget>(doc.Root()->FindById("rt"));
    assert(dp && cp && rt);
    assert(!novaui3::generated::DatePickerGen::DefaultNxml().empty());

    assert(dp->IsoDate() == "2024-02-29");
    assert(novaui3::DatePickerWidget::DaysInMonth(2024, 2) == 29);
    assert(novaui3::DatePickerWidget::DaysInMonth(2026, 2) == 28);
    dp->NextMonth();
    assert(dp->IsoDate() == "2024-03-29");

    assert(cp->ToHex() == "#0A84FF");
    cp->SetHsv(0.0f, 1.0f, 1.0f);
    assert(cp->ToHex() == "#FF0000");

    assert(std::fabs(rt->Rating() - 3.5f) < 0.01f);
    rt->SetRating(4.3f);
    assert(std::fabs(rt->Rating() - 4.5f) < 0.01f);

    std::cout << "[PASS] TestPickersAndRating\n";
}

void TestWindowsAndSystemWidgets() {
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="800" Height="600">
    <Window Id="win" Title="Main App" Resizable="true" />
    <FramelessWindow Id="fwin" Width="800" Height="600" Title="NovaShell" Backdrop="Mica" TitleBarHeight="36" AeroSnap="true" />
    <TrayIcon Id="tray" Icon="novashell" Tooltip="NovaShell" MenuItems="Show,Settings,Quit" />
    <GlobalHotkey Id="hk" Shortcut="Ctrl+Alt+Space" />
    <AppBar Id="bar" Edge="Top" Thickness="36" AutoHide="false" />
    <FileDropTarget Id="drop" AcceptExtensions=".exe,.lnk,.png" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));
    doc.Layout(800.0f, 600.0f, nullptr);

    auto win = std::dynamic_pointer_cast<novaui3::WindowWidget>(doc.Root()->FindById("win"));
    auto fwin = std::dynamic_pointer_cast<novaui3::FramelessWindowWidget>(doc.Root()->FindById("fwin"));
    auto tray = std::dynamic_pointer_cast<novaui3::TrayIconWidget>(doc.Root()->FindById("tray"));
    auto hk = std::dynamic_pointer_cast<novaui3::GlobalHotkeyWidget>(doc.Root()->FindById("hk"));
    auto bar = std::dynamic_pointer_cast<novaui3::AppBarWidget>(doc.Root()->FindById("bar"));
    auto drop = std::dynamic_pointer_cast<novaui3::FileDropTargetWidget>(doc.Root()->FindById("drop"));
    assert(win && fwin && tray && hk && bar && drop);

    win->SetWindowState(novaui3::WindowState::Maximized);
    assert(win->State() == novaui3::WindowState::Maximized);
    assert(fwin->Backdrop() == "mica" && fwin->AeroSnapEnabled());
    assert(fwin->HitTestCaption(100.0f, 20.0f) && !fwin->HitTestCaption(100.0f, 50.0f));

    std::string clickedMenu;
    auto c1 = tray->OnMenuTriggered().Connect([&](const std::string& id) { clickedMenu = id; });
    tray->TriggerMenuItem("Settings");
    assert(clickedMenu == "Settings");

    bool hkFired = false;
    auto c2 = hk->OnTriggered().Connect([&]() { hkFired = true; });
    assert(hk->Spec().ctrl && hk->Spec().alt && hk->Spec().key == "space");
    hk->Trigger();
    assert(hkFired);

    const auto reserved = bar->ReservedBounds(1920.0f, 1080.0f);
    assert(reserved.w == 1920.0f && reserved.h == 36.0f);

    auto accepted = drop->HandleDrop({"app.exe", "readme.txt", "icon.PNG"});
    assert(accepted.size() == 2);

    // Full 55-widget library self-registration check
    assert(novaui3::WidgetRegistry::Instance().RegisteredCount() >= 55);

    std::cout << "[PASS] TestWindowsAndSystemWidgets (RegisteredCount="
              << novaui3::WidgetRegistry::Instance().RegisteredCount() << ")\n";
}

} // namespace

int main() {
    TestPickersAndRating();
    TestWindowsAndSystemWidgets();
    std::cout << "ALL NovaUIWave5Tests PASSED!\n";
    return 0;
}
