#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "NovaUI3/Document.h"
#include "NovaUI3/Reactive.h"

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
            <ItemsControl ItemsSource="{Binding Apps}">
                <ItemTemplate>
                    <AppBtn Label="{Item.Name}" ShellCmd="{Item.ShellCmd}" AppUrl="{Item.AppUrl}" />
                </ItemTemplate>
            </ItemsControl>
        </VStack>
    )"));

    novaui3::DataRecord rec;
    rec["Name"] = std::wstring(L"Git Bash");
    rec["ShellCmd"] = std::string("git-bash.exe --cd=C:\\Repo");
    rec["AppUrl"] = std::string("https://git-scm.com");
    apps.PushBack(std::move(rec));

    MockBackend backend;
    doc.Layout(300.0f, 0.0f, &backend);
    const auto r = doc.Root()->LayoutRect();
    assert(r.w >= 299.0f && r.h >= 40.0f);

    // Click inside first generated row (y = 8 padding + 15 mid = 23)
    assert(doc.OnMouseMove(50.0f, 23.0f));
    assert(doc.OnMouseDown(50.0f, 23.0f, false));
    assert(doc.OnMouseUp(50.0f, 23.0f, false));
    assert(capturedShellCmd == "git-bash.exe --cd=C:\\Repo");
    assert(capturedAppUrl == "https://git-scm.com");

    novaui3::RenderCommandList cmds;
    doc.Paint(cmds);
    assert(!cmds.Empty());
    std::cout << "[PASS] TestComponentReuseParamsAndCommands\n";
}

void TestSlotRegistryAndDynamicTheme() {
    auto slots = std::make_shared<novaui3::SlotRegistry>();
    novaui3::SlotContribution contrib;
    contrib.id = "version_badge";
    contrib.componentName = "VersionBadge";
    contrib.priority = 10;
    contrib.props["Text"] = std::wstring(L"v0.1.0");
    slots->Contribute("footer.extra", std::move(contrib));

    novaui3::UIDocument doc;
    doc.SetSlotRegistry(slots);
    assert(doc.LoadStyleSheetFromString(R"(
        :root { --fg: #F5F5F7; }
        :root[theme="light"] { --fg: #1D1D1F; }
        .box { width: 200px; padding: 8px; }
        .ver { color: var(--fg); font-size: 12px; }
    )"));
    assert(doc.LoadComponentLibraryFromString(R"(
        <ComponentLibrary>
            <Component Name="VersionBadge">
                <Props><Prop Name="Text" Default="" /></Props>
                <Text Class="ver" Text="{Prop Text}" />
            </Component>
        </ComponentLibrary>
    )"));
    assert(doc.LoadViewFromString(R"(
        <VStack Class="box">
            <Slot Name="footer.extra" />
        </VStack>
    )"));

    MockBackend backend;
    doc.Layout(200.0f, 0.0f, &backend);
    assert(doc.Root()->Children().size() == 1);
    doc.SetTheme("light");
    auto lightStyle = doc.Styles().Resolve("Text", {"ver"}, {});
    assert(lightStyle.color == novaui3::Color(0x1D, 0x1D, 0x1F, 255));
    std::cout << "[PASS] TestSlotRegistryAndDynamicTheme\n";
}

} // namespace

int main() {
    TestUtf8RoundTrip();
    TestStyleSheetTokensAndStates();
    TestComponentReuseParamsAndCommands();
    TestSlotRegistryAndDynamicTheme();
    std::cout << "ALL NovaUITests PASSED!\n";
    return 0;
}
