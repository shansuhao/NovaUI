#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include "NovaUI3/ConfigHierarchy.h"
#include "NovaUI3/EventBus.h"

namespace novaui3 {

class NovaApplication;

// ============================================================================
// INovaApp: Standardized application lifecycle contract
// ============================================================================
class INovaApp {
public:
    virtual ~INovaApp() = default;

    // 1. Load product/module/user INI layers or override defaults before startup
    virtual void OnConfigure(ConfigHierarchy& /*config*/) {}

    // 2. Initialize windows, documents, services; return false to abort startup
    virtual bool OnStartup(NovaApplication& /*app*/) { return true; }

    // 3. Per-frame / event-driven update tick (dt clamped to <= 50ms)
    virtual void OnTick(float /*dtSec*/) {}

    // 4. Clean teardown before process exit
    virtual void OnShutdown(NovaApplication& /*app*/) {}
};

struct AppLaunchOptions {
    std::string appName{"NovaApp"};
    std::filesystem::path configDir{"config"};
    int argc{0};
    char** argv{nullptr};
};

// ============================================================================
// NovaApplication: Unified entry host owning ConfigHierarchy, EventBus & Loop
// ============================================================================
class NovaApplication final {
public:
    explicit NovaApplication(AppLaunchOptions opts = {});

    // Optional platform event pump (e.g., Win32 MsgWait/PeekMessage); return false to quit
    void SetPlatformPump(std::function<bool()> pump) { m_platformPump = std::move(pump); }

    int Run(INovaApp& app);
    void RequestQuit(int exitCode = 0) noexcept;

    [[nodiscard]] ConfigHierarchy& Config() noexcept { return m_config; }
    [[nodiscard]] const ConfigHierarchy& Config() const noexcept { return m_config; }
    [[nodiscard]] EventBus& Events() noexcept { return m_events; }
    [[nodiscard]] const EventBus& Events() const noexcept { return m_events; }
    [[nodiscard]] const AppLaunchOptions& Options() const noexcept { return m_options; }
    [[nodiscard]] bool IsRunning() const noexcept { return m_running; }

private:
    void LoadBaseConfigs();

    AppLaunchOptions m_options;
    ConfigHierarchy m_config;
    EventBus m_events;
    ScopedConnection m_configForwardConn;
    std::function<bool()> m_platformPump;
    bool m_running{false};
    bool m_quitRequested{false};
    int m_exitCode{0};
};

} // namespace novaui3

// ============================================================================
// NOVA_APPLICATION_MAIN(AppClass): Standardized single-line program entry point
// ============================================================================
#define NOVA_APPLICATION_MAIN(AppClass)                                      \
    int main(int argc, char** argv) {                                        \
        ::novaui3::AppLaunchOptions opts{};                                  \
        opts.appName = #AppClass;                                            \
        opts.argc = argc;                                                    \
        opts.argv = argv;                                                    \
        ::novaui3::NovaApplication appHost(std::move(opts));                 \
        AppClass appInstance;                                                \
        return appHost.Run(appInstance);                                     \
    }
