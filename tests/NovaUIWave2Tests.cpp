#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/ComboBox.gen.hpp"
#include "NovaUI3/Widgets/Inputs/ComboBox.h"
#include "NovaUI3/Widgets/Inputs/NumberBox.h"
#include "NovaUI3/Widgets/Inputs/RangeSlider.h"
#include "NovaUI3/Widgets/Inputs/RepeatButton.h"
#include "NovaUI3/Widgets/Inputs/Slider.h"
#include "NovaUI3/Widgets/Inputs/TextBox.h"
#include "NovaUI3/Widgets/Inputs/ToggleButton.h"
#include "NovaUI3/Widgets/Inputs/ToggleSwitch.h"
#include "NovaUI3/Widgets/Panels/ScrollView.h"
#include "NovaUI3/Widgets/Panels/SplitView.h"
#include "NovaUI3/Widgets/TextBox.gen.hpp"
#include "NovaUI3/Widgets/WidgetRegistry.h"

namespace {

bool Approx(float a, float b, float eps = 0.5f) {
    return std::fabs(a - b) <= eps;
}

void TestToggleRepeatAndSwitch() {
    novaui3::RegisterBuiltInWidgets();
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="300" Height="200">
    <ToggleButton Id="tb" Text="Bold" />
    <RepeatButton Id="rb" DelayMs="200" IntervalMs="50" Text="+" />
    <ToggleSwitch Id="sw" IsOn="false" OnText="On" OffText="Off" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));

    auto tb = std::dynamic_pointer_cast<novaui3::ToggleButtonWidget>(doc.Root()->FindById("tb"));
    auto rb = std::dynamic_pointer_cast<novaui3::RepeatButtonWidget>(doc.Root()->FindById("rb"));
    auto sw = std::dynamic_pointer_cast<novaui3::ToggleSwitchWidget>(doc.Root()->FindById("sw"));
    assert(tb && rb && sw);

    bool tbLast = false;
    auto c1 = tb->OnToggled().Connect([&](bool v) { tbLast = v; });
    assert(tb->OnClickActivate());
    assert(tb->IsChecked() && tbLast);

    int repeatFires = 0;
    auto c2 = rb->OnRepeatClick().Connect([&]() { ++repeatFires; });
    rb->pressed = true;
    rb->OnTickCustom(0.10f);
    rb->OnTickCustom(0.10f);
    rb->OnTickCustom(0.10f); // 0.20s delay + 2 * 0.05s intervals -> 3 fires
    assert(repeatFires >= 2);
    rb->pressed = false;

    bool swVal = false;
    auto c3 = sw->OnToggled().Connect([&](bool v) { swVal = v; });
    assert(sw->OnClickActivate());
    assert(sw->IsOn() && swVal);
    assert(sw->OnTickCustom(0.05f));

    std::cout << "[PASS] TestToggleRepeatAndSwitch\n";
}

void TestSlidersAndNumberBox() {
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<VStack Width="300" Height="200">
    <Slider Id="sl" Min="0" Max="100" Value="25" Step="5" />
    <RangeSlider Id="rs" Min="0" Max="100" Low="20" High="80" Step="10" />
    <NumberBox Id="nb" Min="0" Max="50" Step="2.5" Precision="1" Value="10" />
</VStack>
)XML";
    assert(doc.LoadViewFromString(xml));

    auto sl = std::dynamic_pointer_cast<novaui3::SliderWidget>(doc.Root()->FindById("sl"));
    auto rs = std::dynamic_pointer_cast<novaui3::RangeSliderWidget>(doc.Root()->FindById("rs"));
    auto nb = std::dynamic_pointer_cast<novaui3::NumberBoxWidget>(doc.Root()->FindById("nb"));
    assert(sl && rs && nb);

    sl->SetValue(33.0f);
    assert(Approx(sl->Value(), 35.0f, 0.01f)); // snapped to step=5
    sl->StepBy(1);
    assert(Approx(sl->Value(), 40.0f, 0.01f));

    rs->SetLow(90.0f); // clamped by High=80
    assert(Approx(rs->Low(), 80.0f, 0.01f));
    rs->SetLow(24.0f);
    assert(Approx(rs->Low(), 20.0f, 0.01f));

    nb->Increment();
    assert(Approx(static_cast<float>(nb->Value()), 12.5f, 0.01f));
    assert(nb->text == L"12.5");
    assert(nb->TryParseAndSet("999"));
    assert(Approx(static_cast<float>(nb->Value()), 50.0f, 0.01f)); // clamped to Max

    std::cout << "[PASS] TestSlidersAndNumberBox\n";
}

void TestTextBoxCommercialEditing() {
    novaui3::UIDocument doc;
    assert(doc.LoadViewFromString(R"(<VStack><TextBox Id="tb" Multiline="true" /></VStack>)"));
    auto tb = std::dynamic_pointer_cast<novaui3::TextBoxWidget>(doc.Root()->FindById("tb"));
    assert(tb && tb->IsMultiline());
    assert(!novaui3::generated::TextBoxGen::DefaultNxml().empty());

    tb->InsertUtf8("Hello NovaUI World");
    assert(tb->text == L"Hello NovaUI World");

    tb->SelectWordAt(7); // selects "NovaUI"
    assert(tb->SelectedText() == L"NovaUI");
    assert(tb->DeleteSelection());
    assert(tb->text == L"Hello  World");

    tb->SelectAll();
    assert(tb->SelectedText() == L"Hello  World");

    tb->SetTextValue("v1");
    tb->InsertUtf8("_v2");
    assert(tb->text == L"v1_v2");
    assert(tb->Undo());
    assert(tb->text == L"v1");
    assert(tb->Redo());
    assert(tb->text == L"v1_v2");

    tb->SetComposition(L"ni");
    assert(tb->CompositionText() == L"ni");

    std::cout << "[PASS] TestTextBoxCommercialEditing\n";
}

void TestComboBoxScrollAndSplitView() {
    novaui3::UIDocument doc;
    const char* xml = R"XML(
<SplitView Id="sp" Width="500" Height="300" Orientation="Horizontal" SplitRatio="0.4" MinPaneSize="100" MaxPaneSize="350">
    <ComboBox Id="cb" Items="Alpha,Beta,Gamma" SelectedIndex="0" IsEditable="true" />
    <ScrollView Id="sv" VerticalScroll="true" HorizontalScroll="false" />
</SplitView>
)XML";
    assert(doc.LoadViewFromString(xml));
    doc.Layout(500.0f, 300.0f, nullptr);

    auto sp = std::dynamic_pointer_cast<novaui3::SplitViewWidget>(doc.Root()->FindById("sp"));
    auto cb = std::dynamic_pointer_cast<novaui3::ComboBoxWidget>(doc.Root()->FindById("cb"));
    auto sv = std::dynamic_pointer_cast<novaui3::ScrollViewWidget>(doc.Root()->FindById("sv"));
    assert(sp && cb && sv);
    assert(!novaui3::generated::ComboBoxGen::DefaultNss().empty());

    assert(Approx(cb->LayoutRect().w, 200.0f));
    assert(Approx(sv->LayoutRect().w, 296.0f)); // 500 - 200 - 4px splitter

    sp->DragSplitterTo(300.0f);
    assert(Approx(sp->SplitRatio(), 0.6f, 0.01f));
    sp->ResetSplit();
    assert(Approx(sp->SplitRatio(), 0.4f, 0.01f));

    // ComboBox overlay & filter
    cb->SetFilterText("am");
    assert(cb->FilteredItems().size() == 1 && cb->FilteredItems()[0] == "Gamma");
    cb->OpenDropdown(doc.Overlays());
    assert(doc.Overlays().Count() == 1);
    cb->CloseDropdown(doc.Overlays());
    assert(doc.Overlays().Empty());

    // ScrollView clamping
    sv->SetContentExtent(296.0f, 1000.0f);
    sv->ScrollBy(0.0f, 150.0f);
    assert(Approx(sv->ScrollOffsetY(), 150.0f));
    sv->ScrollBy(0.0f, 5000.0f);
    assert(Approx(sv->ScrollOffsetY(), 700.0f));

    std::cout << "[PASS] TestComboBoxScrollAndSplitView\n";
}

} // namespace

int main() {
    TestToggleRepeatAndSwitch();
    TestSlidersAndNumberBox();
    TestTextBoxCommercialEditing();
    TestComboBoxScrollAndSplitView();
    std::cout << "ALL NovaUIWave2Tests PASSED!\n";
    return 0;
}
