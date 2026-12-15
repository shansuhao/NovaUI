#include "NovaUI3/Application.h"
#include <algorithm>
#include <chrono>

namespace novaui3 {

NovaApplication::NovaApplication(AppLaunchOptions opts)
    : m_options(std::move(opts)) {
    m_configForwardConn = m_config.OnChanged().Connect([this](const ConfigChangeRecord& rec) {
        m_events.Publish(ConfigChangedEvent{rec});
    });
}

void NovaApplication::LoadBaseConfigs() {
    if (m_options.configDir.empty()) return;
    (void)m_config.LoadLayerFromFile(ConfigLayer::System, m_options.configDir / "system.ini");
    (void)m_config.LoadLayerFromFile(ConfigLayer::Framework, m_options.configDir / "framework.ini");
}

void NovaApplication::RequestQuit(int exitCode) noexcept {
    m_exitCode = exitCode;
    m_quitRequested = true;
}

int NovaApplication::Run(INovaApp& app) {
    m_quitRequested = false;
    m_exitCode = 0;

    LoadBaseConfigs();
    app.OnConfigure(m_config);

    if (!app.OnStartup(*this)) {
        m_exitCode = 1;
        app.OnShutdown(*this);
        return m_exitCode;
    }

    m_running = true;
    m_events.Publish(AppStartupEvent{m_options.argc});

    auto lastTime = std::chrono::steady_clock::now();
    while (!m_quitRequested) {
        if (m_platformPump && !m_platformPump()) {
            break;
        }
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::clamp(std::chrono::duration<float>(now - lastTime).count(), 0.0f, 0.05f);
        lastTime = now;

        app.OnTick(dt);
    }

    m_running = false;
    m_events.Publish(AppShutdownEvent{m_exitCode});
    app.OnShutdown(*this);
    return m_exitCode;
}

} // namespace novaui3
