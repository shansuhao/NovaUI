#include "NovaDiagnosticsPlugin/DiagnosticsPlugin.h"

#include <mutex>
#include <unordered_map>

namespace novaui3::plugins::diagnostics {

namespace {

class InMemoryTelemetryService final : public ITelemetryService, public novaui3::arch::IServiceLifecycle {
public:
    void OnPostConstruct() override {
        RecordMetric("plugin.diagnostics.started", 1.0);
    }

    void OnPreDestroy() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_metrics.clear();
    }

    void RecordMetric(const std::string& name, double value) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_metrics[name] = value;
        ++m_totalCount;
    }

    [[nodiscard]] size_t MetricCount() const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_totalCount;
    }

    [[nodiscard]] double LastValue(const std::string& name) const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_metrics.find(name);
        return it != m_metrics.end() ? it->second : 0.0;
    }

private:
    mutable std::mutex m_mutex;
    std::unordered_map<std::string, double> m_metrics;
    size_t m_totalCount{0};
};

class TelemetryAspect final : public novaui3::arch::IAspectInterceptor {
public:
    explicit TelemetryAspect(novaui3::arch::ServiceContainer& services) : m_services(services) {}

    [[nodiscard]] const char* Name() const noexcept override { return "novaui.plugin.diagnostics.telemetry_aspect"; }
    [[nodiscard]] int Order() const noexcept override { return 30; }

    void Invoke(novaui3::arch::InvocationContext& ctx, const std::function<void()>& proceed) override {
        proceed();
        if (auto telemetry = m_services.TryResolve<ITelemetryService>()) {
            telemetry->RecordMetric("aop.invoke." + ctx.targetName + "." + ctx.methodName, ctx.elapsedMs);
        }
    }

private:
    novaui3::arch::ServiceContainer& m_services;
};

} // namespace

void DiagnosticsPluginAutoConfig::Configure(novaui3::arch::ServiceContainer& container) {
    if (!container.Has<ITelemetryService>()) {
        container.AddSingleton<ITelemetryService>([](novaui3::arch::ServiceContainer&) {
            return std::make_shared<InMemoryTelemetryService>();
        });
    }
}

novaui3::PluginMetadata DiagnosticsPlugin::Metadata() const noexcept {
    return novaui3::PluginMetadata{
        "novaui.plugin.diagnostics",
        "3.2.0",
        "Isolated telemetry/AOP diagnostics plugin demonstrating zero third-party leakage",
        "diagnostics"};
}

bool DiagnosticsPlugin::OnLoad(novaui3::PluginContext& ctx) {
    (void)ctx;
    if (m_initialized) return true;
    m_telemetry = std::make_shared<InMemoryTelemetryService>();
    m_initialized = true;
    return true;
}

void DiagnosticsPlugin::OnUnload() {
    m_telemetry.reset();
    m_initialized = false;
}

void* DiagnosticsPlugin::QueryInterface(std::string_view ifaceName) noexcept {
    if (ifaceName == "novaui.telemetry.v1" && m_telemetry) {
        return m_telemetry.get();
    }
    return nullptr;
}

void DiagnosticsPlugin::WireInto(novaui3::arch::ApplicationContext& appCtx) {
    appCtx.RegisterAutoConfig(std::make_shared<DiagnosticsPluginAutoConfig>());
    appCtx.AddAspect(std::make_shared<novaui3::arch::TimingAspect>());
    appCtx.AddAspect(std::make_shared<TelemetryAspect>(appCtx.Services()));
}

} // namespace novaui3::plugins::diagnostics
