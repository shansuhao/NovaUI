#pragma once

#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include "NovaUI3/Document.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"
#include "NovaUI3BackendWin32/D2DRenderBackend.h"
#include "NovaUI3BackendWin32/Win32WindowHost.h"

namespace novaui3::scenarios {

inline std::filesystem::path FindDefaultThemeNss() {
    for (const auto& candidate : {
             std::filesystem::path("theme/default.nss"),
             std::filesystem::path("../theme/default.nss"),
             std::filesystem::path("../../theme/default.nss"),
             std::filesystem::path("E:/MyProject/NovaUI/theme/default.nss")}) {
        if (std::filesystem::exists(candidate)) return candidate;
    }
    return {};
}

// Runs a scenario either in headless offscreen PNG capture mode (--capture <out.png>)
// or as a real interactive Win32 Direct2D/DirectComposition desktop application.
inline int RunScenarioApp(
    int argc,
    char** argv,
    const win32::Win32WindowOptions& winOpts,
    UIDocument& doc,
    const std::function<void(IRenderBackend& backend)>& onPrepare = nullptr,
    const std::function<bool(float dt, IRenderBackend& backend)>& onTick = nullptr,
    bool darkBackdrop = true) {
    RegisterBuiltInWidgets();
    const auto themePath = FindDefaultThemeNss();
    if (!themePath.empty()) {
        doc.LoadStyleSheetFromFile(themePath);
    }

    std::filesystem::path capturePath;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string_view(argv[i]) == "--capture") {
            capturePath = std::filesystem::path(argv[++i]);
        }
    }

    if (!capturePath.empty()) {
        win32::D2DRenderBackend backend;
        if (!backend.InitializeCore()) {
            std::cerr << "[Scenario] Failed to initialize D2D core\n";
            return 2;
        }
        if (onPrepare) onPrepare(backend);
        if (onTick) onTick(0.016f, backend);
        doc.Layout(static_cast<float>(winOpts.widthDip), static_cast<float>(winOpts.heightDip), &backend);
        RenderCommandList cmds;
        doc.Paint(cmds);
        std::error_code ec;
        std::filesystem::create_directories(capturePath.parent_path(), ec);
        if (!backend.CaptureToPng(
                cmds,
                static_cast<float>(winOpts.widthDip),
                static_cast<float>(winOpts.heightDip),
                1.0f,
                capturePath,
                true,
                darkBackdrop)) {
            std::cerr << "[Scenario] CaptureToPng failed: " << capturePath.string() << "\n";
            return 3;
        }
        std::cout << "[PASS] Captured scenario PNG (" << cmds.Commands().size()
                  << " draw cmds): " << capturePath.string() << "\n";
        return 0;
    }

    win32::Win32WindowHost host;
    if (!host.Create(winOpts, &doc)) return 1;
    if (onPrepare) onPrepare(host.Backend());
    host.Show();
    return host.RunMessageLoop([&](float dt) {
        return onTick ? onTick(dt, host.Backend()) : false;
    });
}

} // namespace novaui3::scenarios
