#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "NovaUI3/Document.h"
#include "NovaUI3/Reactive.h"
#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/HotReloadWatcher.h"
#include "NovaUI3BackendWin32/PopupWindowHost.h"
#include "NovaUI3BackendWin32/Win32Diagnostics.h"

namespace {

namespace fs = std::filesystem;

fs::path ResolveStudioAsset(const fs::path& rel) {
    wchar_t exeBuf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exeBuf, MAX_PATH);
    const fs::path exeDir = fs::path(exeBuf).parent_path();
    const fs::path candidates[] = {
        exeDir / L"studio_assets" / rel,
        fs::current_path() / L"examples" / L"studio_showcase_demo" / L"assets" / rel
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c, ec)) return c;
    }
    return exeDir / L"studio_assets" / rel;
}

class StudioViewModel final : public novaui3::ViewModel {
public:
    novaui3::Observable<bool> IsLightTheme{false};
    novaui3::Observable<bool> EnableBackdrop{true};
    novaui3::Observable<float> GlassOpacity{88.0f};
    novaui3::Observable<std::wstring> OpacityLabel{L"88%"};
    novaui3::Observable<std::wstring> ListStats{L"10,000 项 (O(1) 渲染)"};
    novaui3::Observable<std::wstring> DropStatus{L"拖拽任意 .exe / .lnk 文件至此区域绑定"};
    novaui3::ObservableCollection VirtualItems;

    StudioViewModel() {
        BindProp("IsLightTheme", IsLightTheme);
        BindProp("EnableBackdrop", EnableBackdrop);
        BindProp("GlassOpacity", GlassOpacity);
        BindProp("OpacityLabel", OpacityLabel);
        BindProp("ListStats", ListStats);
        BindProp("DropStatus", DropStatus);
        BindCollection("VirtualItems", VirtualItems);
    }

    void Populate10k(const std::wstring& filter = L"", int highlightRow = 1) {
        static const wchar_t* kTags[] = {L"Shell", L"Git", L"D3D12", L"Plugin", L"Core"};
        std::vector<novaui3::DataRecord> out;
        out.reserve(filter.empty() ? 10000 : 256);
        for (int i = 0; i < 10000; ++i) {
            std::wstring title = L"命令项 #" + std::to_wstring(i + 1) + L" · "
                + ((i % 3 == 0) ? L"Open Git Bash Here" : ((i % 3 == 1) ? L"启动 D3D12 Shader 热重载" : L"同步 NovaUI 设计 Token"));
            if (!filter.empty() && title.find(filter) == std::wstring::npos) continue;

            novaui3::DataRecord r;
            const bool sel = (static_cast<int>(out.size()) == highlightRow);
            r["Id"] = "row_" + std::to_string(i);
            r["Title"] = std::move(title);
            r["Tag"] = std::wstring(kTags[i % 5]);
            r["RowClass"] = std::string(sel ? "vlist-row selected" : "vlist-row");
            r["Selected"] = sel;
            out.push_back(std::move(r));
        }
        ListStats.Set(std::to_wstring(out.size()) + L" 项 (O(1) 渲染)");
        VirtualItems.SetItems(std::move(out));
    }
};

} // namespace

int wmain(int argc, wchar_t** argv) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    std::string theme = "dark";
    std::wstring capturePath;
    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        auto nextVal = [&]() -> std::wstring {
            return (i + 1 < argc) ? std::wstring(argv[++i]) : std::wstring();
        };
        if (arg == L"--theme") theme = novaui3::WideToUtf8(nextVal());
        else if (arg == L"--capture") capturePath = nextVal();
    }

    auto vm = std::make_shared<StudioViewModel>();
    auto cmds = std::make_shared<novaui3::CommandRegistry>();
    vm->IsLightTheme.Set(theme == "light");

    novaui3::UIDocument doc;
    doc.SetViewModel(vm);
    doc.SetCommandRegistry(cmds);
    doc.SetTheme(theme);

    novaui3::win32::PopupWindowHost host;
    novaui3::UiDispatcher dispatcher;

    vm->BindMethod("OnThemeToggled", [&](const novaui3::ParamBag&) {
        const bool light = vm->IsLightTheme.Get();
        doc.SetTheme(light ? "light" : "dark");
        host.ApplyBackdrop(
            vm->EnableBackdrop.Get() ? novaui3::win32::BackdropMode::Acrylic : novaui3::win32::BackdropMode::None,
            !light);
    });
    vm->BindMethod("OnBackdropToggled", [&](const novaui3::ParamBag&) {
        host.ApplyBackdrop(
            vm->EnableBackdrop.Get() ? novaui3::win32::BackdropMode::Acrylic : novaui3::win32::BackdropMode::None,
            !vm->IsLightTheme.Get());
    });
    vm->BindMethod("OnOpacityChanged", [&](const novaui3::ParamBag&) {
        const int pct = static_cast<int>(std::lround(vm->GlassOpacity.Get()));
        vm->OpacityLabel.Set(std::to_wstring(pct) + L"%");
    });
    vm->BindMethod("OnSearchChanged", [&](const novaui3::ParamBag& p) {
        if (auto it = p.find("text"); it != p.end()) {
            vm->Populate10k(novaui3::VariantToWide(it->second), 0);
        }
    });
    vm->BindMethod("OnFilesDropped", [&](const novaui3::ParamBag& p) {
        if (auto it = p.find("droppedFile"); it != p.end()) {
            const fs::path fp(novaui3::VariantToWide(it->second));
            vm->DropStatus.Set(L"已绑定拖入文件: " + fp.filename().wstring());
        }
    });
    cmds->Register("item.run", [&](const novaui3::ParamBag& p) {
        std::cout << "[Studio] Executed " << novaui3::GetParamString(p, "Id") << "\n";
    });

    const fs::path stylePath = ResolveStudioAsset(L"styles/studio.nss");
    const fs::path viewPath = ResolveStudioAsset(L"views/studio.nxml");
    novaui3::win32::InitializeDefaultWin32Diagnostics(
        fs::temp_directory_path() / "NovaUI" / "studio_showcase.log");
    if (!doc.LoadStyleSheetFromFile(stylePath) || !doc.LoadViewFromFile(viewPath)) {
        std::cerr << "[Studio] Failed to load studio assets.\n";
        CoUninitialize();
        return 1;
    }

    vm->Populate10k(L"", 1);

    novaui3::win32::D2DRenderBackend backend;
    if (!backend.InitializeCore()) {
        CoUninitialize();
        return 2;
    }

    if (!capturePath.empty()) {
        doc.Layout(440.0f, 0.0f, &backend);
        const auto rootRect = doc.Root()->LayoutRect();
        novaui3::RenderCommandList list;
        doc.Paint(list);
        const bool ok = backend.CaptureToPng(
            list,
            std::ceil(rootRect.w),
            std::ceil(rootRect.h),
            1.5f,
            capturePath,
            true,
            theme != "light");
        CoUninitialize();
        return ok ? 0 : 3;
    }

    novaui3::win32::PopupWindowOptions opts;
    opts.title = L"NovaUI v0.5.0 Studio Showcase";
    opts.screenX = 240;
    opts.screenY = 120;
    opts.maxWidthDip = 440.0f;
    opts.maxHeightDip = 760.0f;
    opts.shadowMarginDip = 24.0f;
    opts.dismissOnDeactivate = false;
    opts.acceptFileDrop = true;
    opts.backdrop = novaui3::win32::BackdropMode::Acrylic;
    opts.darkMode = (theme != "light");

    host.SetDispatcher(&dispatcher);
    if (!host.Create(doc, backend, opts)) {
        CoUninitialize();
        return 4;
    }

    novaui3::win32::HotReloadWatcher watcher;
    watcher.Start(stylePath.parent_path().parent_path(), dispatcher, [&](const fs::path& changed) {
        std::wcout << L"[HotReload] Detected change: " << changed.filename().wstring() << L"\n";
        doc.Styles().Clear();
        (void)doc.LoadStyleSheetFromFile(stylePath);
        (void)doc.Reload();
    });

    host.ShowAndRunModal();
    watcher.Stop();
    CoUninitialize();
    return 0;
}
