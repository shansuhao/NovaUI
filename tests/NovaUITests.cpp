#include <atomic>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include "NovaUI3/Document.h"
#include "NovaUI3/Reactive.h"

#undef assert
#define assert(expr)                                                               \
    do {                                                                           \
        if (!(expr)) {                                                             \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " #expr "\n"; \
            std::exit(1);                                                          \
        }                                                                          \
    } while (0)

namespace {

class MockBackend final : public novaui3::IRenderBackend {
public:
    novaui3::Vec2 MeasureText(
        const std::wstring& text,
        const std::wstring&,
        float fontSize,
        novaui3::FontWeight,
        float maxWidth) override {
        const float w = std::min(maxWidth, static_cast<float>(text.size()) * fontSize * 0.6f);
        return novaui3::Vec2{w, fontSize * 1.4f};
    }

    bool RenderFrame(const novaui3::RenderCommandList& cmds, float, float, float) override {
        lastCommandCount = cmds.Commands().size();
        return true;
    }

    std::size_t lastCommandCount{0};
};

void TestUtf8RoundTrip() {
    const std::string src = "打开 Git Bash Here · 中文🚀测试";
    const std::wstring wide = novaui3::Utf8ToWide(src);
    const std::string back = novaui3::WideToUtf8(wide);
    assert(back == src);
    std::cout << "[PASS] TestUtf8RoundTrip\n";
}

void TestStyleSheetTokensAndStates() {
    novaui3::StyleSheet sheet;
    const std::string nss = R"(
        :root { --bg: #1C1D22; --hover: #0A84FF; }
        :root[theme="light"] { --bg: #F7F8FB; --hover: #007AFF; }
        @keyframes pop { 0% { opacity: 0.0; scale: 0.95; duration: 100ms; } 100% { opacity: 1.0; scale: 1.0; } }
        .btn { background: var(--bg); border-radius: 8px; transition: scale 120ms spring(400, 26); }
        .btn:hover { background: var(--hover); scale: 1.1; }
    )";
    assert(sheet.LoadFromString(nss));

    auto darkNormal = sheet.Resolve("Button", {"btn"}, {});
    assert(darkNormal.background == novaui3::Color(0x1C, 0x1D, 0x22, 255));
    assert(std::fabs(darkNormal.borderRadius - 8.0f) < 0.01f);

    auto darkHover = sheet.Resolve("Button", {"btn"}, {novaui3::PseudoState::Hover});
    assert(darkHover.background == novaui3::Color(0x0A, 0x84, 0xFF, 255));
    assert(std::fabs(darkHover.scale - 1.1f) < 0.01f);

    sheet.SetTheme("light");
    auto lightNormal = sheet.Resolve("Button", {"btn"}, {});
    assert(lightNormal.background == novaui3::Color(0xF7, 0xF8, 0xFB, 255));

    const auto* kf = sheet.FindKeyframe("pop");
    assert(kf != nullptr && kf->steps.size() == 2);
    std::cout << "[PASS] TestStyleSheetTokensAndStates\n";
}

void TestCascadeSelectors() {
    novaui3::UIDocument doc;
    assert(doc.LoadStyleSheetFromString(R"(
        .row { width: 240px; height: 32px; background: #222226; }
        .row:hover { background: #0A84FF; }
        .label { color: #B0B4C0; }
        .row:hover > .label { color: #FFFFFF; }
        .badge-txt { color: #888899; }
        .row:hover .badge-txt { color: #FFEEAA; }
    )"));
    assert(doc.LoadViewFromString(R"(
        <HStack Id="r1" Class="row" Interactive="true">
            <Text Id="lbl" Class="label" Text="Git Bash" />
            <Box><Text Id="btxt" Class="badge-txt" Text="扩展" /></Box>
        </HStack>
    )"));

    MockBackend backend;
    doc.Layout(240.0f, 32.0f, &backend);

    auto lbl = doc.Root()->FindById("lbl");
    auto btxt = doc.Root()->FindById("btxt");
    assert(lbl && btxt);
    assert(lbl->resolvedStyle.color == novaui3::Color(0xB0, 0xB4, 0xC0, 255));
    assert(btxt->resolvedStyle.color == novaui3::Color(0x88, 0x88, 0x99, 255));

    // Hover parent row -> child '>' and descendant ' ' rules cascade automatically!
    assert(doc.OnMouseMove(20.0f, 16.0f));
    assert(lbl->resolvedStyle.color == novaui3::Color(0xFF, 0xFF, 0xFF, 255));
    assert(btxt->resolvedStyle.color == novaui3::Color(0xFF, 0xEE, 0xAA, 255));
    std::cout << "[PASS] TestCascadeSelectors\n";
}

void TestComponentReuseParamsAndCommands() {
    auto cmdReg = std::make_shared<novaui3::CommandRegistry>();
    std::string capturedShellCmd;
    std::string capturedAppUrl;
    cmdReg->Register("launch.item", [&](const novaui3::ParamBag& params) {
        capturedShellCmd = novaui3::GetParamString(params, "shellCmd");
        capturedAppUrl = novaui3::GetParamString(params, "appUrl");
    });

    auto vm = std::make_shared<novaui3::ViewModel>();
    novaui3::ObservableCollection apps;
    vm->BindCollection("Apps", apps);

    novaui3::UIDocument doc;
    doc.SetCommandRegistry(cmdReg);
    doc.SetViewModel(vm);
    assert(doc.LoadStyleSheetFromString(R"(
        .root { width: 300px; padding: 8px; gap: 4px; }
        .row  { height: 30px; padding: 0px 8px; background: #222226; }
    )"));
    assert(doc.LoadComponentLibraryFromString(R"(
        <ComponentLibrary>
            <Component Name="AppBtn">
                <Props>
                    <Prop Name="Label" Default="" />
                    <Prop Name="ShellCmd" Default="" />
                    <Prop Name="AppUrl" Default="" />
                </Props>
                <HStack Class="row" Interactive="true" OnClick="{Command launch.item}">
                    <Params>
                        <Param Key="shellCmd" Value="{Prop ShellCmd}" />
                        <Param Key="appUrl" Value="{Prop AppUrl}" />
                    </Params>
                    <Text Text="{Prop Label}" />
                </HStack>
            </Component>
        </ComponentLibrary>
    )"));
    assert(doc.LoadViewFromString(R"(
        <VStack Class="root">
            <ItemsControl KeyField="Id" ItemsSource="{Binding Apps}">
                <ItemTemplate>
                    <AppBtn Label="{Item.Name}" ShellCmd="{Item.ShellCmd}" AppUrl="{Item.AppUrl}" />
                </ItemTemplate>
            </ItemsControl>
        </VStack>
    )"));

    novaui3::DataRecord rec;
    rec["Id"] = std::string("git_bash");
    rec["Name"] = std::wstring(L"Git Bash");
    rec["ShellCmd"] = std::string("git-bash.exe --cd=C:\\Repo");
    rec["AppUrl"] = std::string("https://git-scm.com");
    apps.PushBack(rec);

    MockBackend backend;
    doc.Layout(300.0f, 0.0f, &backend);
    const auto r = doc.Root()->LayoutRect();
    assert(r.w >= 299.0f && r.h >= 40.0f);

    // Verify incremental KeyDiff preserves UIElement pointer identity!
    auto itemsHost = doc.Root()->Children().front();
    const auto* ptrBefore = itemsHost->Children().front().get();
    novaui3::DataRecord rec2;
    rec2["Id"] = std::string("vscode");
    rec2["Name"] = std::wstring(L"VS Code");
    rec2["ShellCmd"] = std::string("code .");
    apps.SetItems({rec, rec2});
    assert(itemsHost->Children().size() == 2);
    assert(itemsHost->Children().front().get() == ptrBefore);

    doc.Layout(300.0f, 0.0f, &backend);
    assert(doc.OnMouseMove(50.0f, 23.0f));
    assert(doc.OnMouseDown(50.0f, 23.0f, false));
    assert(doc.OnMouseUp(50.0f, 23.0f, false));
    assert(capturedShellCmd == "git-bash.exe --cd=C:\\Repo");
    assert(capturedAppUrl == "https://git-scm.com");

    novaui3::RenderCommandList cmds;
    doc.Paint(cmds);
    assert(!cmds.Empty());
    std::cout << "[PASS] TestComponentReuseParamsAndCommands (with KeyDiff)\n";
}

void TestVirtualizingList10k() {
    auto vm = std::make_shared<novaui3::ViewModel>();
    novaui3::ObservableCollection bigList;
    vm->BindCollection("BigList", bigList);

    std::vector<novaui3::DataRecord> records;
    records.reserve(10000);
    for (int i = 0; i < 10000; ++i) {
        novaui3::DataRecord r;
        r["Title"] = L"Item #" + std::to_wstring(i);
        records.push_back(std::move(r));
    }
    bigList.SetItems(std::move(records));

    novaui3::UIDocument doc;
    doc.SetViewModel(vm);
    assert(doc.LoadStyleSheetFromString(R"(
        .vlist { width: 280px; height: 256px; }
        .vrow  { height: 32px; padding: 0px 8px; }
    )"));
    assert(doc.LoadViewFromString(R"(
        <VirtualizingList Id="vl" Class="vlist" ItemHeight="32" ItemsSource="{Binding BigList}">
            <ItemTemplate>
                <HStack Class="vrow"><Text Text="{Item.Title}" /></HStack>
            </ItemTemplate>
        </VirtualizingList>
    )"));

    MockBackend backend;
    doc.Layout(280.0f, 256.0f, &backend);
    auto vl = doc.Root()->FindById("vl");
    assert(vl != nullptr);
    assert(vl->virtualTotalCount == 10000);
    // Only visible rows + overscan materialized (<< 10000!)
    assert(vl->Children().size() <= 30);
    assert(std::fabs(vl->contentHeight - 320000.0f) < 1.0f);

    // Wheel scroll down by 3200px (100 rows)
    assert(doc.OnMouseWheel(100.0f, 100.0f, 3200.0f));
    for (int f = 0; f < 60; ++f) doc.Update(0.016f);
    assert(vl->virtualStartIndex >= 90);
    assert(vl->Children().size() <= 30);
    std::cout << "[PASS] TestVirtualizingList10k (materialized=" << vl->Children().size() << "/10000)\n";
}

void TestControlsFocusGraphAndDropFiles() {
    auto vm = std::make_shared<novaui3::ViewModel>();
    novaui3::Observable<bool> darkToggle{false};
    novaui3::Observable<float> opacitySlider{0.5f};
    vm->BindProp("DarkToggle", darkToggle);
    vm->BindProp("OpacitySlider", opacitySlider);

    std::wstring droppedCaptured;
    vm->BindMethod("HandleDrop", [&](const novaui3::ParamBag& p) {
        if (auto it = p.find("droppedFile"); it != p.end()) {
            droppedCaptured = novaui3::VariantToWide(it->second);
        }
    });

    novaui3::UIDocument doc;
    doc.SetViewModel(vm);
    assert(doc.LoadStyleSheetFromString(R"(
        .panel { width: 320px; padding: 12px; gap: 8px; }
        .toggle { width: 42px; height: 22px; }
        .slider { width: 200px; height: 24px; }
        .input  { width: 220px; height: 30px; padding: 4px 8px; }
    )"));
    assert(doc.LoadViewFromString(R"(
        <VStack Class="panel" OnDrop="HandleDrop">
            <ToggleSwitch Id="tg" Class="toggle" Checked="{Binding DarkToggle}" Tooltip="切换深浅主题" />
            <Slider Id="sl" Class="slider" Value="{Binding OpacitySlider}" Min="0" Max="100" />
            <TextInput Id="ti" Class="input" Placeholder="输入搜索..." />
        </VStack>
    )"));

    MockBackend backend;
    doc.Layout(320.0f, 0.0f, &backend);

    // Tab FocusGraph cycling: tg -> sl -> ti
    assert(doc.MoveFocus(+1));
    assert(doc.FocusedElement()->id == "tg");
    // Space toggles ToggleSwitch & updates Observable<bool>
    assert(doc.OnKeyDown(0x20));
    assert(darkToggle.Get() == true);

    assert(doc.MoveFocus(+1));
    assert(doc.FocusedElement()->id == "sl");
    assert(doc.OnKeyDown(0x27)); // VK_RIGHT increments slider
    assert(opacitySlider.Get() > 0.5f);

    assert(doc.MoveFocus(+1));
    assert(doc.FocusedElement()->id == "ti");
    assert(doc.OnTextInput(L'N'));
    assert(doc.OnTextInput(L'o'));
    assert(doc.OnTextInput(L'v'));
    assert(doc.OnTextInput(L'a'));
    assert(doc.FocusedElement()->text == L"Nova");
    assert(doc.GetFocusedCaretRect().has_value());

    // Ctrl+A + Backspace clears input
    assert(doc.OnKeyDown(0x41, false, true));
    assert(doc.OnTextInput(L'\b'));
    assert(doc.FocusedElement()->text.empty());

    // Hover Tooltip triggers after 0.45s
    const auto tgRect = doc.Root()->FindById("tg")->LayoutRect();
    assert(doc.OnMouseMove(tgRect.x + 5.0f, tgRect.y + 5.0f));
    assert(doc.Update(0.5f));

    // File Drag & Drop routing
    assert(doc.OnDropFiles(20.0f, 20.0f, {L"C:\\Tools\\demo.exe"}));
    assert(droppedCaptured == L"C:\\Tools\\demo.exe");
    std::cout << "[PASS] TestControlsFocusGraphAndDropFiles\n";
}

void TestUiDispatcherThreadSafety() {
    novaui3::UiDispatcher dispatcher;
    std::atomic<int> wakeCount{0};
    dispatcher.SetWakeCallback([&]() { wakeCount.fetch_add(1); });

    int totalOnUi = 0;
    std::thread worker([&]() {
        for (int i = 0; i < 100; ++i) {
            dispatcher.Post([&]() { ++totalOnUi; });
        }
    });
    worker.join();

    assert(wakeCount.load() == 100);
    const std::size_t drained = dispatcher.Drain();
    assert(drained == 100);
    assert(totalOnUi == 100);
    std::cout << "[PASS] TestUiDispatcherThreadSafety\n";
}

} // namespace

int main() {
    TestUtf8RoundTrip();
    TestStyleSheetTokensAndStates();
    TestCascadeSelectors();
    TestComponentReuseParamsAndCommands();
    TestVirtualizingList10k();
    TestControlsFocusGraphAndDropFiles();
    TestUiDispatcherThreadSafety();
    std::cout << "ALL 7 NovaUITests (v0.5.0) PASSED!\n";
    return 0;
}
