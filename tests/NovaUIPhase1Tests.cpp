#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "NovaUI3/Application.h"
#include "NovaUI3/ConfigHierarchy.h"
#include "NovaUI3/Delegate.h"
#include "NovaUI3/EventBus.h"
#ifdef NOVAUI_HAS_WIN32_D2D
#include "NovaUI3BackendWin32/Win32MessageRouter.h"
#endif

namespace {

void TestConfigHierarchyCascadingAndPersistence() {
    novaui3::ConfigHierarchy cfg;

    // Built-in System & Framework defaults exist out of the box
    assert(cfg.GetBool("system", "dpi_aware", false));
    assert(cfg.GetString("theme", "default") == "dark");
    assert(cfg.GetInt("interaction", "hover_enter_delay_ms") == 160);
    assert(std::fabs(cfg.GetFloat("animation", "default_spring_stiffness") - 380.0f) < 0.01f);

    // Higher layers override lower layers: Local > Global > Module > Product > Framework > System
    cfg.LoadLayerFromString(novaui3::ConfigLayer::Product, "[theme]\ndefault = light\n[app]\nname = Studio\n");
    assert(cfg.GetString("theme", "default") == "light");
    assert(cfg.GetString("app", "name") == "Studio");

    cfg.LoadLayerFromString(novaui3::ConfigLayer::Module, "[theme]\ndefault = high-contrast\n");
    assert(cfg.GetString("theme", "default") == "high-contrast");

    int changeEvents = 0;
    auto conn = cfg.OnChanged().Connect([&](const novaui3::ConfigChangeRecord& rec) {
        ++changeEvents;
        assert(rec.layer == novaui3::ConfigLayer::Local);
        assert(rec.key == "default");
    });

    cfg.Set(novaui3::ConfigLayer::Local, "theme", "default", "midnight");
    assert(cfg.GetString("theme", "default") == "midnight");
    assert(changeEvents == 1);

    // Clearing Local falls back cleanly to Module
    cfg.ClearLayer(novaui3::ConfigLayer::Local);
    assert(cfg.GetString("theme", "default") == "high-contrast");

    // Round-trip save & load
    const auto tmpPath = std::filesystem::temp_directory_path() / L"novaui_phase1_test.ini";
    assert(cfg.SaveLayerToFile(novaui3::ConfigLayer::Product, tmpPath));
    cfg.ClearLayer(novaui3::ConfigLayer::Product);
    assert(cfg.GetString("app", "name").empty());
    assert(cfg.LoadLayerFromFile(novaui3::ConfigLayer::Product, tmpPath));
    assert(cfg.GetString("app", "name") == "Studio");
    std::error_code ec;
    std::filesystem::remove(tmpPath, ec);

    std::cout << "[PASS] TestConfigHierarchyCascadingAndPersistence\n";
}

void TestDelegatePriorityRaiiAndWeakAntiUaf() {
    novaui3::Delegate<int> sig;
    std::vector<int> order;

    auto cLow = sig.Connect([&](int v) { order.push_back(v + 1); }, 0);
    auto cHigh = sig.Connect([&](int v) { order.push_back(v + 100); }, 10);

    sig.Broadcast(5);
    assert(order.size() == 2 && order[0] == 105 && order[1] == 6);

    // RAII disconnect
    cHigh.Reset();
    order.clear();
    sig.Broadcast(5);
    assert(order.size() == 1 && order[0] == 6);

    // weak_ptr anti-UAF auto-prune
    int weakCalls = 0;
    {
        auto owner = std::make_shared<int>(42);
        auto cWeak = sig.ConnectWeak(std::weak_ptr<int>(owner), [&](int) { ++weakCalls; });
        sig.Broadcast(1);
        assert(weakCalls == 1);
        owner.reset();
        sig.Broadcast(1);
        assert(weakCalls == 1); // Skipped & pruned safely
    }

    std::cout << "[PASS] TestDelegatePriorityRaiiAndWeakAntiUaf\n";
}

void TestEventBusAndNovaApplicationLifecycle() {
    struct DemoApp final : novaui3::INovaApp {
        int ticks{0};
        bool configured{false};
        bool started{false};
        bool shutdown{false};
        int configEvents{0};
        novaui3::ScopedConnection cfgConn;
        novaui3::NovaApplication* host{nullptr};

        void OnConfigure(novaui3::ConfigHierarchy& cfg) override {
            configured = true;
            cfg.LoadLayerFromString(novaui3::ConfigLayer::Product, "[demo]\nmax_ticks = 3\n");
        }

        bool OnStartup(novaui3::NovaApplication& app) override {
            host = &app;
            started = true;
            cfgConn = app.Events().Subscribe<novaui3::ConfigChangedEvent>([this](const novaui3::ConfigChangedEvent&) {
                ++configEvents;
            });
            app.Config().Set(novaui3::ConfigLayer::Local, "demo", "live", "true");
            return true;
        }

        void OnTick(float) override {
            ++ticks;
            if (ticks >= host->Config().GetInt("demo", "max_ticks", 1)) {
                host->RequestQuit(0);
            }
        }

        void OnShutdown(novaui3::NovaApplication&) override {
            shutdown = true;
        }
    };

    novaui3::AppLaunchOptions opts;
    opts.appName = "Phase1Demo";
    opts.configDir = std::filesystem::path("E:/MyProject/NovaUI/config");
    novaui3::NovaApplication host(std::move(opts));

    bool gotStartupEvt = false;
    bool gotShutdownEvt = false;
    auto s1 = host.Events().Subscribe<novaui3::AppStartupEvent>([&](const novaui3::AppStartupEvent&) {
        gotStartupEvt = true;
    });
    auto s2 = host.Events().Subscribe<novaui3::AppShutdownEvent>([&](const novaui3::AppShutdownEvent& e) {
        gotShutdownEvt = (e.exitCode == 0);
    });

    DemoApp app;
    const int exitCode = host.Run(app);
    assert(exitCode == 0);
    assert(app.configured && app.started && app.shutdown);
    assert(app.ticks == 3);
    assert(app.configEvents == 1);
    assert(gotStartupEvt && gotShutdownEvt);

    std::cout << "[PASS] TestEventBusAndNovaApplicationLifecycle\n";
}

#ifdef NOVAUI_HAS_WIN32_D2D
void TestWin32MessageRouterDispatchAndFallthrough() {
    novaui3::win32::Win32MessageRouter router;
    int firstCalls = 0;
    int secondCalls = 0;

    // First handler inspects and falls through (returns nullopt)
    router.On(WM_APP + 50, [&](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        ++firstCalls;
        return std::nullopt;
    });
    // Second handler consumes and returns 777
    router.On(WM_APP + 50, [&](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> {
        ++secondCalls;
        return static_cast<LRESULT>(777);
    });

    assert(router.HasHandlers(WM_APP + 50));
    const LRESULT res = router.Dispatch(nullptr, WM_APP + 50, 0, 0);
    assert(res == 777);
    assert(firstCalls == 1 && secondCalls == 1);

    std::cout << "[PASS] TestWin32MessageRouterDispatchAndFallthrough\n";
}
#endif

} // namespace

int main() {
    TestConfigHierarchyCascadingAndPersistence();
    TestDelegatePriorityRaiiAndWeakAntiUaf();
    TestEventBusAndNovaApplicationLifecycle();
#ifdef NOVAUI_HAS_WIN32_D2D
    TestWin32MessageRouterDispatchAndFallthrough();
#endif
    std::cout << "ALL NovaUIPhase1Tests PASSED!\n";
    return 0;
}
