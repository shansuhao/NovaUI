#include <cassert>
#include <iostream>
#include <memory>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/Overlays/Popover.h"
#include "NovaUI3/Widgets/Overlays/Tooltip.h"
#include "NovaUI3/Widgets/Primitives/Avatar.h"
#include "NovaUI3/Widgets/Primitives/RichText.h"
#include "NovaUI3/Widgets/TabView.gen.hpp"
#include "NovaUI3/Widgets/Views/Breadcrumb.h"
#include "NovaUI3/Widgets/Views/Card.h"
#include "NovaUI3/Widgets/Views/ContextMenu.h"
#include "NovaUI3/Widgets/Views/Expander.h"
#include "NovaUI3/Widgets/Views/MenuBar.h"
#include "NovaUI3/Widgets/Views/NavigationView.h"
#include "NovaUI3/Widgets/Views/StatusBar.h"
#include "NovaUI3/Widgets/Views/TabView.h"
#include "NovaUI3/Widgets/Views/ToolBar.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace {

void TestNavigationAndCompositeViews() {
    novaui3::RegisterBuiltInWidgets();
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="600" Height="400">
    <MenuBar Id="mb" Menus="File,Edit,View,Help" />
    <Card Id="card" Title="Settings" Subtitle="Appearance & Theme" />
    <Expander Id="exp" Header="Advanced" IsExpanded="false">
        <Text Text="Hidden Details" />
    </Expander>
    <TabView Id="tabs" Tabs="General,Keybindings,Plugins" SelectedIndex="0" Closable="true" />
    <NavigationView Id="nav" Items="Home,Projects,Settings" Compact="false" SelectedKey="Home" />
    <Breadcrumb Id="bc" Path="C:/Users/Dev/NovaUI/core/widgets/views" MaxVisible="4" />
    <ToolBar Id="tb" Width="100" Height="32">
        <Button Width="40" Height="28" Text="A" />
        <Button Width="40" Height="28" Text="B" />
        <Button Width="40" Height="28" Text="C" />
    </ToolBar>
    <StatusBar Id="sb" LeftText="Ready" CenterText="UTF-8" RightText="Ln 42" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));
    doc.Layout(600.0f, 400.0f, nullptr);

    auto mb = std::dynamic_pointer_cast<novaui3::MenuBarWidget>(doc.Root()->FindById("mb"));
    auto card = std::dynamic_pointer_cast<novaui3::CardWidget>(doc.Root()->FindById("card"));
    auto exp = std::dynamic_pointer_cast<novaui3::ExpanderWidget>(doc.Root()->FindById("exp"));
    auto tabs = std::dynamic_pointer_cast<novaui3::TabViewWidget>(doc.Root()->FindById("tabs"));
    auto nav = std::dynamic_pointer_cast<novaui3::NavigationViewWidget>(doc.Root()->FindById("nav"));
    auto bc = std::dynamic_pointer_cast<novaui3::BreadcrumbWidget>(doc.Root()->FindById("bc"));
    auto tb = std::dynamic_pointer_cast<novaui3::ToolBarWidget>(doc.Root()->FindById("tb"));
    auto sb = std::dynamic_pointer_cast<novaui3::StatusBarWidget>(doc.Root()->FindById("sb"));
    assert(mb && card && exp && tabs && nav && bc && tb && sb);
    assert(!novaui3::generated::TabViewGen::DefaultNxml().empty());

    assert(mb->Menus().size() == 4);
    mb->SetActiveMenu(1);
    assert(mb->ActiveMenuIndex() == 1);

    assert(card->Title() == L"Settings" && card->Subtitle() == L"Appearance & Theme");

    assert(!exp->IsExpanded());
    assert(exp->OnClickActivate());
    assert(exp->IsExpanded());

    tabs->SelectTab(2);
    assert(tabs->SelectedIndex() == 2);
    assert(tabs->CloseTab(2));
    assert(tabs->Tabs().size() == 2 && tabs->SelectedIndex() == 1);

    assert(nav->RailWidth() == 220.0f);
    nav->ToggleCompact();
    assert(nav->RailWidth() == 48.0f);

    auto disp = bc->DisplaySegments();
    assert(disp.size() == 4 && disp[1] == "...");

    assert(tb->OverflowCount() == 1);
    assert(sb->LeftText() == L"Ready" && sb->RightText() == L"Ln 42");

    std::cout << "[PASS] TestNavigationAndCompositeViews\n";
}

void TestRichTextAvatarAndOverlays() {
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="400" Height="200">
    <RichText Id="rt" Text="Hello " />
    <Avatar Id="av" Name="Suhao Shan" Size="40" />
    <ContextMenu Id="cm" Items="Copy,Paste,Delete" />
    <Tooltip Id="tt" Text="Save File" DelayMs="450" />
    <Popover Id="po" Placement="Bottom" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));

    auto rt = std::dynamic_pointer_cast<novaui3::RichTextWidget>(doc.Root()->FindById("rt"));
    auto av = std::dynamic_pointer_cast<novaui3::AvatarWidget>(doc.Root()->FindById("av"));
    auto cm = std::dynamic_pointer_cast<novaui3::ContextMenuWidget>(doc.Root()->FindById("cm"));
    auto tt = std::dynamic_pointer_cast<novaui3::TooltipWidget>(doc.Root()->FindById("tt"));
    auto po = std::dynamic_pointer_cast<novaui3::PopoverWidget>(doc.Root()->FindById("po"));
    assert(rt && av && cm && tt && po);

    rt->AddSpan(novaui3::RichSpan{L"NovaUI", novaui3::Color(10, 132, 255, 255), novaui3::FontWeight::Bold, true});
    assert(rt->PlainText() == L"Hello NovaUI");
    assert(av->Initials() == "SS");

    cm->ShowAt(doc.Overlays(), 50.0f, 60.0f);
    assert(cm->IsOpen() && doc.Overlays().Count() == 1);
    cm->Close(doc.Overlays());
    assert(!cm->IsOpen() && doc.Overlays().Empty());

    tt->SetHoverActive(true, doc.Overlays());
    assert(!tt->TickHover(0.20f, doc.Overlays()));
    assert(tt->TickHover(0.30f, doc.Overlays()));
    assert(tt->IsShown() && doc.Overlays().Count() == 1);
    tt->SetHoverActive(false, doc.Overlays());
    assert(!tt->IsShown() && doc.Overlays().Empty());

    bool closedFired = false;
    auto c = po->OnClosed().Connect([&]() { closedFired = true; });
    po->Open(doc.Overlays());
    assert(po->IsOpen() && doc.Overlays().Count() == 1);
    po->Close(doc.Overlays());
    assert(!po->IsOpen() && closedFired && doc.Overlays().Empty());

    std::cout << "[PASS] TestRichTextAvatarAndOverlays\n";
}

} // namespace

int main() {
    TestNavigationAndCompositeViews();
    TestRichTextAvatarAndOverlays();
    std::cout << "ALL NovaUIWave3Tests PASSED!\n";
    return 0;
}
