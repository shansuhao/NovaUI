#pragma once

// ============================================================================
// ScenarioHarness.h — 100% Platform-Isolated App Harness (ZERO <Windows.h>!)
// Supports both live interactive desktop mode and `--capture/--snapshot <png>`.
// ============================================================================
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include "NovaUI3/Document.h"
#include "NovaUI3/PlatformWindow.h"
#include "NovaUI3/Widgets/WidgetRegistry.h"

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

inline int RunScenarioApp(
    int argc,
    char** argv,
    const WindowDesc& desc,
    UIDocument& doc,
    const std::function<void(IPlatformWindow&)>& onReady = nullptr,
    const std::function<bool(float dt, IPlatformWindow&)>& onTick = nullptr,
    bool isDarkBackdrop = true) {
    RegisterBuiltInWidgets();
    if (const auto themePath = FindDefaultThemeNss(); !themePath.empty()) {
        doc.LoadStyleSheetFromFile(themePath);
    }

    auto win = CreatePlatformWindow();
    if (!win) {
        std::cerr << "[Scenario] CreatePlatformWindow failed\n";
        return 1;
    }

    std::filesystem::path snapshotPath;
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--snapshot" || arg == "--capture") {
            snapshotPath = argv[++i];
        }
    }

    if (!win->Create(desc, &doc)) {
        std::cerr << "[Scenario] Window Create failed\n";
        return 2;
    }
    if (onReady) onReady(*win);

    if (!snapshotPath.empty()) {
        if (onTick) (void)onTick(0.016f, *win);
        std::error_code ec;
        std::filesystem::create_directories(snapshotPath.parent_path(), ec);
        const bool ok = win->CaptureToPng(
            snapshotPath,
            static_cast<float>(desc.widthDip),
            static_cast<float>(desc.heightDip),
            1.0f,
            isDarkBackdrop);
        std::cout << "[Scenario] Snapshot " << (ok ? "SAVED: " : "FAILED: ") << snapshotPath.string() << "\n";
        return ok ? 0 : 3;
    }

    win->Show();
    return win->Run([&](float dt) {
        return onTick ? onTick(dt, *win) : false;
    });
}

} // namespace novaui3::scenarios
