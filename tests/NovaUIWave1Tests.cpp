#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/Panels/Canvas.h"
#include "NovaUI3/Widgets/Panels/DockPanel.h"
#include "NovaUI3/Widgets/Panels/Grid.h"
#include "NovaUI3/Widgets/Panels/WrapPanel.h"
#include "NovaUI3/Widgets/Primitives/Badge.h"
#include "NovaUI3/Widgets/Primitives/Button.h"
#include "NovaUI3/Widgets/Primitives/CheckBox.h"
#include "NovaUI3/Widgets/Primitives/ProgressBar.h"
#include "NovaUI3/Widgets/Primitives/RadioButton.h"
#include "NovaUI3/Widgets/Border.gen.hpp"
#include "NovaUI3/Widgets/Button.gen.hpp"
#include "NovaUI3/Widgets/Canvas.gen.hpp"
#include "NovaUI3/Widgets/CheckBox.gen.hpp"
#include "NovaUI3/Widgets/Divider.gen.hpp"
#include "NovaUI3/Widgets/DockPanel.gen.hpp"
#include "NovaUI3/Widgets/Grid.gen.hpp"
#include "NovaUI3/Widgets/Icon.gen.hpp"
#include "NovaUI3/Widgets/Image.gen.hpp"
#include "NovaUI3/Widgets/StackPanel.gen.hpp"
#include "NovaUI3/Widgets/TextBlock.gen.hpp"
#include "NovaUI3/Widgets/WrapPanel.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3/Widgets/Primitives/Spinner.h"

namespace {

bool Approx(float a, float b, float eps = 0.5f) {
    return std::fabs(a - b) <= eps;
}

void TestGridPanelLayoutAndSpans() {
    novaui3::UIDocument doc;
    assert(doc.LoadViewFromString(R"(
        <Grid Width="400" Height="200" Columns="100, 1*, 2*" Rows="50, *" ColumnGap="10" RowGap="10">
            <Box Id="c00" Grid.Row="0" Grid.Column="0" />
            <Box Id="c01" Grid.Row="0" Grid.Column="1" Grid.ColumnSpan="2" />
            <Box Id="c11" Grid.Row="1" Grid.Column="1" />
            <Box Id="c12" Grid.Row="1" Grid.Column="2" />
        </Grid>
    )"));

    doc.Layout(400.0f, 200.0f, nullptr);
    // Available width after 2 colGaps (20px) and 100px fixed col = 280px -> 1* = 93.33, 2* = 186.67
    const auto r00 = doc.Root()->FindById("c00")->LayoutRect();
    const auto r01 = doc.Root()->FindById("c01")->LayoutRect();
    const auto r11 = doc.Root()->FindById("c11")->LayoutRect();
    const auto r12 = doc.Root()->FindById("c12")->LayoutRect();

    assert(Approx(r00.x, 0.0f) && Approx(r00.w, 100.0f) && Approx(r00.h, 50.0f));
    assert(Approx(r01.x, 110.0f) && Approx(r01.w, 290.0f) && Approx(r01.h, 50.0f));
    assert(Approx(r11.y, 60.0f) && Approx(r11.h, 140.0f) && Approx(r11.w, 93.33f));
    assert(Approx(r12.w, 186.67f) && Approx(r12.x, 110.0f + 93.33f + 10.0f));

    std::cout << "[PASS] TestGridPanelLayoutAndSpans\n";
}

void TestWrapDockAndCanvasPanels() {
    // 1. WrapPanel auto-wrapping
    novaui3::UIDocument wrapDoc;
    assert(wrapDoc.LoadViewFromString(R"(
        <WrapPanel Width="220" Height="200" ItemGap="10" LineGap="12">
            <Box Id="w0" Width="100" Height="30" />
            <Box Id="w1" Width="100" Height="30" />
            <Box Id="w2" Width="100" Height="30" />
        </WrapPanel>
    )"));
    wrapDoc.Layout(220.0f, 200.0f, nullptr);
    assert(Approx(wrapDoc.Root()->FindById("w0")->LayoutRect().x, 0.0f));
    assert(Approx(wrapDoc.Root()->FindById("w1")->LayoutRect().x, 110.0f));
    assert(Approx(wrapDoc.Root()->FindById("w2")->LayoutRect().x, 0.0f));
    assert(Approx(wrapDoc.Root()->FindById("w2")->LayoutRect().y, 42.0f));

    // 2. DockPanel (Top + Left + LastChildFill)
    novaui3::UIDocument dockDoc;
    assert(dockDoc.LoadViewFromString(R"(
        <DockPanel Width="400" Height="300" LastChildFill="true">
            <Box Id="topBar" Dock="Top" Height="40" />
            <Box Id="sideNav" Dock="Left" Width="120" />
            <Box Id="content" />
        </DockPanel>
    )"));
    dockDoc.Layout(400.0f, 300.0f, nullptr);
    const auto topR = dockDoc.Root()->FindById("topBar")->LayoutRect();
    const auto sideR = dockDoc.Root()->FindById("sideNav")->LayoutRect();
    const auto mainR = dockDoc.Root()->FindById("content")->LayoutRect();
    assert(Approx(topR.w, 400.0f) && Approx(topR.h, 40.0f));
    assert(Approx(sideR.y, 40.0f) && Approx(sideR.w, 120.0f) && Approx(sideR.h, 260.0f));
    assert(Approx(mainR.x, 120.0f) && Approx(mainR.y, 40.0f) && Approx(mainR.w, 280.0f) && Approx(mainR.h, 260.0f));

    // 3. Canvas absolute positioning
    novaui3::UIDocument canvasDoc;
    assert(canvasDoc.LoadViewFromString(R"(
        <Canvas Width="300" Height="200">
            <Box Id="pinTL" Width="50" Height="30" Canvas.Left="15" Canvas.Top="25" />
            <Box Id="pinBR" Width="60" Height="40" Canvas.Right="10" Canvas.Bottom="20" />
        </Canvas>
    )"));
    canvasDoc.Layout(300.0f, 200.0f, nullptr);
    const auto tl = canvasDoc.Root()->FindById("pinTL")->LayoutRect();
    const auto br = canvasDoc.Root()->FindById("pinBR")->LayoutRect();
    assert(Approx(tl.x, 15.0f) && Approx(tl.y, 25.0f));
    assert(Approx(br.x, 230.0f) && Approx(br.y, 140.0f));

    std::cout << "[PASS] TestWrapDockAndCanvasPanels\n";
}

void TestPrimitivesThemeAndInteractions() {
    novaui3::UIDocument doc;
    assert(doc.LoadStyleSheetFromFile("E:/MyProject/NovaUI/theme/default.nss"));
    assert(doc.LoadViewFromString(R"(
        <VStack Width="320" Height="260" Gap="8">
            <Button Id="btn" Variant="primary" Text="Apply" />
            <CheckBox Id="chk" IsThreeState="true" Text="Enable Feature" />
            <HStack Id="radioGroup" Gap="12">
                <RadioButton Id="r1" GroupName="mode" Text="Dark" />
                <RadioButton Id="r2" GroupName="mode" Text="Light" />
            </HStack>
            <Badge Id="bdg" Variant="success" Text="LIVE" />
            <ProgressBar Id="pb" Progress="0.65" />
            <Spinner Id="spn" Active="true" />
        </VStack>
    )"));
    doc.Layout(320.0f, 260.0f, nullptr);

    // Button Delegate & Primary variant
    auto btn = std::dynamic_pointer_cast<novaui3::ButtonWidget>(doc.Root()->FindById("btn"));
    assert(btn != nullptr && btn->VariantName() == "primary");
    int btnClicks = 0;
    auto cBtn = btn->OnClicked().Connect([&]() { ++btnClicks; });
    assert(btn->OnClickActivate() && btnClicks == 1);

    // CheckBox Tri-state cycle: Unchecked -> Checked -> Indeterminate -> Unchecked
    auto chk = std::dynamic_pointer_cast<novaui3::CheckBoxWidget>(doc.Root()->FindById("chk"));
    assert(chk != nullptr && chk->State() == novaui3::CheckState::Unchecked);
    chk->OnClickActivate();
    assert(chk->State() == novaui3::CheckState::Checked);
    chk->OnClickActivate();
    assert(chk->State() == novaui3::CheckState::Indeterminate);
    chk->OnClickActivate();
    assert(chk->State() == novaui3::CheckState::Unchecked);

    // RadioButton mutual exclusion within same GroupName
    auto r1 = std::dynamic_pointer_cast<novaui3::RadioButtonWidget>(doc.Root()->FindById("r1"));
    auto r2 = std::dynamic_pointer_cast<novaui3::RadioButtonWidget>(doc.Root()->FindById("r2"));
    assert(r1 != nullptr && r2 != nullptr);
    r1->Select();
    assert(r1->IsSelected() && !r2->IsSelected());
    r2->Select();
    assert(!r1->IsSelected() && r2->IsSelected());

    // ProgressBar & Spinner tick + paint
    auto pb = std::dynamic_pointer_cast<novaui3::ProgressBarWidget>(doc.Root()->FindById("pb"));
    auto spn = std::dynamic_pointer_cast<novaui3::SpinnerWidget>(doc.Root()->FindById("spn"));
    assert(pb != nullptr && Approx(pb->Progress(), 0.65f, 0.01f));
    assert(spn != nullptr && spn->OnTickCustom(0.016f));

    // OverlayHost Z-order & modal hit blocking
    auto lowOverlay = std::make_shared<novaui3::UIElement>("Box", novaui3::ElementType::Box);
    lowOverlay->SetLayoutRect(novaui3::Rect{0, 0, 100, 100});
    auto modalOverlay = std::make_shared<novaui3::UIElement>("Box", novaui3::ElementType::Box);
    modalOverlay->SetLayoutRect(novaui3::Rect{50, 50, 100, 100});
    doc.Overlays().Push("tip", lowOverlay, 10, false);
    doc.Overlays().Push("dlg", modalOverlay, 200, true);
    assert(doc.Overlays().HasModal());
    assert(doc.Overlays().HitTestTopMost(10.0f, 10.0f) == modalOverlay); // Modal blocks clicks outside it

    novaui3::RenderCommandList cmds;
    doc.Paint(cmds);
    doc.Overlays().PaintAll(cmds, doc.Styles(), 320.0f, 260.0f);
    assert(!cmds.Empty());

    std::cout << "[PASS] TestPrimitivesThemeAndInteractions\n";
}

void TestSixPiecePipelineAndKeyboardA11y() {
    // 1. Verify compile-time generated .gen.hpp artifacts from NovaUIC
    namespace CBGen = novaui3::generated::CheckBoxGen;
    namespace BtnGen = novaui3::generated::ButtonGen;
    assert(CBGen::kTagName == "CheckBox");
    assert(CBGen::kClassName == "CheckBoxWidget");
    assert(!CBGen::DefaultNxml().empty());
    assert(!CBGen::DefaultNss().empty());
    assert(CBGen::Props::kIsThreeState == "IsThreeState");
    assert(BtnGen::kTagName == "Button");

    // 2. Load embedded generated .nss + .nxml and test strong-typed Refs::Bind()
    novaui3::UIDocument genDoc;
    assert(genDoc.LoadStyleSheetFromFile("E:/MyProject/NovaUI/theme/default.nss"));
    assert(genDoc.LoadStyleSheetFromString(std::string(CBGen::DefaultNss())));
    assert(genDoc.LoadComponentLibraryFromString(std::string(CBGen::DefaultNxml())));
    assert(genDoc.LoadViewFromString(R"(<CheckBox Text="AutoGen" />)") );
    auto refs = CBGen::Refs::Bind(genDoc.Root());
    assert(refs.root != nullptr && refs.indicator != nullptr && refs.label != nullptr);
    assert(refs.label->text == L"AutoGen");

    // 3. Keyboard accessibility: Tab focus + Space/Enter activation + 7-state style resolution
    novaui3::UIDocument a11yDoc;
    assert(a11yDoc.LoadStyleSheetFromFile("E:/MyProject/NovaUI/theme/default.nss"));
    assert(a11yDoc.LoadViewFromString(R"(
        <VStack Width="300" Height="160">
            <CheckBox Id="kbChk" Text="Keyboard Toggle" />
            <Button Id="kbBtn" Variant="primary" Text="Submit" />
        </VStack>
    )"));
    a11yDoc.Layout(300.0f, 160.0f, nullptr);

    auto chk = std::dynamic_pointer_cast<novaui3::CheckBoxWidget>(a11yDoc.Root()->FindById("kbChk"));
    auto btn = std::dynamic_pointer_cast<novaui3::ButtonWidget>(a11yDoc.Root()->FindById("kbBtn"));
    assert(chk && btn);

    // Tab focuses CheckBox -> Space activates it
    assert(a11yDoc.OnKeyDown(0x09 /*VK_TAB*/));
    assert(a11yDoc.FocusedElement() == chk);
    assert(a11yDoc.OnKeyDown(0x20 /*VK_SPACE*/));
    assert(chk->State() == novaui3::CheckState::Checked);

    // Verify focused & error state styles resolve from theme/default.nss
    const auto focusStyle = a11yDoc.Styles().Resolve("CheckBox", {}, {novaui3::PseudoState::Focused});
    assert(focusStyle.borderWidth > 1.0f);
    const auto errStyle = a11yDoc.Styles().Resolve("CheckBox", {"error"}, {});
    assert(errStyle.color == novaui3::Color(0xFF, 0x45, 0x3A, 255));

    // Tab moves focus to Button -> Enter fires OnClicked
    int enterClicks = 0;
    auto cEnter = btn->OnClicked().Connect([&]() { ++enterClicks; });
    assert(a11yDoc.OnKeyDown(0x09 /*VK_TAB*/));
    assert(a11yDoc.FocusedElement() == btn);
    assert(a11yDoc.OnKeyDown(0x0D /*VK_RETURN*/));
    assert(enterClicks == 1);

    std::cout << "[PASS] TestSixPiecePipelineAndKeyboardA11y\n";
}

void TestAllSixteenWave1WidgetsBatchGenerated() {
    novaui3::RegisterBuiltInWidgets();
    const auto& reg = novaui3::WidgetRegistry::Instance();

    // All 16 Wave-1 components + aliases registered in WidgetRegistry
    for (const char* tag : {
             "TextBlock", "Text", "Label", "Icon", "Image", "Divider",
             "Badge", "ProgressBar", "Spinner", "Button", "CheckBox", "RadioButton",
             "Border", "Box", "StackPanel", "VStack", "HStack",
             "Grid", "WrapPanel", "DockPanel", "Canvas"}) {
        assert(reg.Contains(tag));
        assert(reg.Create(tag) != nullptr);
    }

    // Verify NovaUIC --batch generated .gen.hpp/.gen.cpp for all panels & core primitives
    assert(!novaui3::generated::TextBlockGen::DefaultNxml().empty());
    assert(!novaui3::generated::IconGen::DefaultNss().empty());
    assert(!novaui3::generated::ImageGen::DefaultNxml().empty());
    assert(!novaui3::generated::DividerGen::DefaultNss().empty());
    assert(!novaui3::generated::BorderGen::DefaultNxml().empty());
    assert(!novaui3::generated::StackPanelGen::DefaultNss().empty());
    assert(!novaui3::generated::GridGen::DefaultNxml().empty());
    assert(!novaui3::generated::WrapPanelGen::DefaultNss().empty());
    assert(!novaui3::generated::DockPanelGen::DefaultNxml().empty());
    assert(!novaui3::generated::CanvasGen::DefaultNss().empty());

    std::cout << "[PASS] TestAllSixteenWave1WidgetsBatchGenerated\n";
}

} // namespace

int main() {
    TestGridPanelLayoutAndSpans();
    TestWrapDockAndCanvasPanels();
    TestPrimitivesThemeAndInteractions();
    TestSixPiecePipelineAndKeyboardA11y();
    TestAllSixteenWave1WidgetsBatchGenerated();
    std::cout << "ALL NovaUIWave1Tests PASSED!\n";
    return 0;
}
